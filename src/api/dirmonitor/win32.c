#include <SDL3/SDL.h>
#include <windows.h>


struct dirmonitor_internal {
  bool pending;
  OVERLAPPED ov;
  HANDLE cmd_event, stop_event, io_event;
  HANDLE pending_handle; // to be swapped to handle
  HANDLE handle; // only accessed by worker
  CRITICAL_SECTION mutex;
};


int get_changes_dirmonitor(struct dirmonitor_internal* monitor, char* buffer, int buffer_size) {
  HANDLE new_handle = NULL;

  EnterCriticalSection(&monitor->mutex);
  bool pending = monitor->pending;
  if (monitor->pending) {
    new_handle = monitor->pending_handle;
    monitor->pending_handle = NULL;
    monitor->pending = false;
    ResetEvent(monitor->cmd_event);
  }
  LeaveCriticalSection(&monitor->mutex);

  if (pending && new_handle) {
    // swap handle
    if (monitor->handle) CloseHandle(monitor->handle);
    monitor->handle = new_handle;
  } else if (pending && !new_handle) {
    // close existing, but no new handle yet
    if (monitor->handle) CloseHandle(monitor->handle);
    monitor->handle = NULL;
  }

  if (!monitor->handle) {
    // wait for more handles
    HANDLE wait_handles[2] = { monitor->cmd_event, monitor->stop_event };
    WaitForMultipleObjects(2, wait_handles, FALSE, INFINITE);
    // parent will retry this function
    return 0;
  }

  memset(&monitor->ov, 0, sizeof(OVERLAPPED));
  monitor->ov.hEvent = monitor->io_event;
  ResetEvent(monitor->io_event);
  if (ReadDirectoryChangesW(monitor->handle, buffer, buffer_size, TRUE, FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME, NULL, &monitor->ov, NULL)
    || GetLastError() == ERROR_IO_PENDING) {
    // wait for ReadDirectoryChangesW or stop / cmd to return
    HANDLE wait_io_handles[3] = { monitor->io_event, monitor->stop_event, monitor->cmd_event };
    DWORD wait_result = WaitForMultipleObjects(3, wait_io_handles, FALSE, INFINITE);
    if (wait_result != WAIT_OBJECT_0)
      CancelIoEx(monitor->handle, &monitor->ov);
    // even if IO is cancelled, we need to drain the overlapped
    DWORD transferred = 0;
    if (GetOverlappedResult(monitor->handle, &monitor->ov, &transferred, TRUE)) {
      return transferred;
    } else if (GetLastError() != ERROR_OPERATION_ABORTED) {
      // close the handle so next iteration waits for a new handle instead of spinning
      CloseHandle(monitor->handle);
      monitor->handle = NULL;
    }
  } else {
    // close the handle so next iteration waits for a new handle instead of spinning
    CloseHandle(monitor->handle);
    monitor->handle = NULL;
  }
  return 0;
}


struct dirmonitor_internal* init_dirmonitor() {
  struct dirmonitor_internal *monitor = SDL_calloc(1, sizeof(struct dirmonitor_internal));
  if (!monitor) return NULL;
  InitializeCriticalSection(&monitor->mutex);
  monitor->cmd_event = CreateEventA(NULL, FALSE, FALSE, NULL);
  monitor->stop_event = CreateEventA(NULL, TRUE, FALSE, NULL);
  monitor->io_event = CreateEventA(NULL, TRUE, FALSE, NULL);
  if (!monitor->cmd_event || !monitor->stop_event || !monitor->io_event) goto cleanup;
  return monitor;

cleanup:
  if (monitor->cmd_event) CloseHandle(monitor->cmd_event);
  if (monitor->stop_event) CloseHandle(monitor->stop_event);
  if (monitor->io_event) CloseHandle(monitor->io_event);
  DeleteCriticalSection(&monitor->mutex);
  SDL_free(monitor);
  return NULL;
}


static void close_pending_handle(struct dirmonitor_internal* monitor) {
  if (monitor->pending && monitor->pending_handle)
    CloseHandle(monitor->pending_handle);
  monitor->pending = false;
  monitor->pending_handle = NULL;
  SetEvent(monitor->cmd_event);
}


void shutdown_dirmonitor(struct dirmonitor_internal* monitor) {
  EnterCriticalSection(&monitor->mutex);
  close_pending_handle(monitor);
  SetEvent(monitor->stop_event);
  LeaveCriticalSection(&monitor->mutex);
}


void deinit_dirmonitor(struct dirmonitor_internal* monitor) {
  if (monitor->handle) CloseHandle(monitor->handle); // this is after thread join so its fine
  CloseHandle(monitor->cmd_event);
  CloseHandle(monitor->io_event);
  CloseHandle(monitor->stop_event);
  DeleteCriticalSection(&monitor->mutex);
}


int translate_changes_dirmonitor(struct dirmonitor_internal* monitor, char* buffer, int buffer_size, int (*change_callback)(int, const char*, void*), void* data) {
  for (FILE_NOTIFY_INFORMATION* info = (FILE_NOTIFY_INFORMATION*)buffer; (char*)info < buffer + buffer_size; info = (FILE_NOTIFY_INFORMATION*)(((char*)info) + info->NextEntryOffset)) {
    char transform_buffer[MAX_PATH*4];
    int count = WideCharToMultiByte(CP_UTF8, 0, (WCHAR*)info->FileName, info->FileNameLength / 2, transform_buffer, MAX_PATH*4 - 1, NULL, NULL);
    change_callback(count, transform_buffer, data);
    if (!info->NextEntryOffset)
      break;
  }
  return 0;
}


int add_dirmonitor(struct dirmonitor_internal* monitor, const char* path) {
  HANDLE handle = CreateFileA(path, FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED, NULL);
  if (handle == INVALID_HANDLE_VALUE) return -1;
  EnterCriticalSection(&monitor->mutex);
  close_pending_handle(monitor);
  monitor->pending_handle = handle;
  monitor->pending = true;
  LeaveCriticalSection(&monitor->mutex);
  return 1;
}


void remove_dirmonitor(struct dirmonitor_internal* monitor, int fd) {
  EnterCriticalSection(&monitor->mutex);
  close_pending_handle(monitor);
  monitor->pending = true;
  LeaveCriticalSection(&monitor->mutex);
}


int get_mode_dirmonitor() { return 1; }
