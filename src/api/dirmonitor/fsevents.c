#include <SDL3/SDL.h>
#include <fcntl.h>
#include <unistd.h>
#include <dispatch/dispatch.h>
#include <CoreServices/CoreServices.h>

struct dirmonitor_internal {
  SDL_Mutex* lock;
  char** changes;
  size_t count;
  FSEventStreamRef stream;
  int fds[2];
};

static dispatch_queue_t fs_event_queue;

struct dirmonitor_internal* init_dirmonitor() {
  static bool queue_registered = false;
  if (!queue_registered) {
    fs_event_queue = dispatch_queue_create("com.lite-xl.dirmonitor.fsevent", NULL);
    if (!fs_event_queue) return NULL;
    queue_registered = true;
  }

  struct dirmonitor_internal* monitor = SDL_calloc(1, sizeof(struct dirmonitor_internal));
  if (!monitor) return NULL;

  monitor->fds[0] = monitor->fds[1] = -1;
  if (!(monitor->lock = SDL_CreateMutex())) goto cleanup;

  if (pipe(monitor->fds) == -1) goto cleanup;
  if (fcntl(monitor->fds[0], F_SETFD, FD_CLOEXEC) == -1) goto cleanup;
  if (fcntl(monitor->fds[1], F_SETFD, FD_CLOEXEC) == -1) goto cleanup;
  int flags = fcntl(monitor->fds[1], F_GETFL);
  if (flags == -1 || fcntl(monitor->fds[1], F_SETFL, flags | O_NONBLOCK) == -1)
    goto cleanup;

  return monitor;

cleanup:
  if (monitor->lock) SDL_DestroyMutex(monitor->lock);
  if (monitor->fds[0] != -1) close(monitor->fds[0]);
  if (monitor->fds[1] != -1) close(monitor->fds[1]);
  SDL_free(monitor);
  return NULL;
}


static void noop(void *_) {}


static void stop_monitor_stream(struct dirmonitor_internal* monitor) {
  if (monitor->stream) {
    FSEventStreamStop(monitor->stream);
    FSEventStreamInvalidate(monitor->stream);
    FSEventStreamRelease(monitor->stream);
    // this call makes sure this stream's event is all flushed
    // (it waits for noop to be called, which it will, after all events before it finishes)
    // this makes sure no stream callback is called after this point, so we can free the memory
    dispatch_sync_f(fs_event_queue, NULL, noop);
    monitor->stream = NULL;

    SDL_LockMutex(monitor->lock);
    if (monitor->count > 0) {
      for (size_t i = 0; i<monitor->count; i++) {
        SDL_free(monitor->changes[i]);
      }
      SDL_free(monitor->changes);
      monitor->changes = NULL;
      monitor->count = 0;
    }
    SDL_UnlockMutex(monitor->lock);
  }
}


void shutdown_dirmonitor(struct dirmonitor_internal* monitor) {
  write(monitor->fds[1], "", 1);
}


void deinit_dirmonitor(struct dirmonitor_internal* monitor) {
  stop_monitor_stream(monitor);
  close(monitor->fds[0]);
  close(monitor->fds[1]);
  SDL_DestroyMutex(monitor->lock);
}


static void stream_callback(
  ConstFSEventStreamRef streamRef,
  void* monitor_ptr,
  size_t numEvents,
  void* eventPaths,
  const FSEventStreamEventFlags eventFlags[],
  const FSEventStreamEventId eventIds[]
)
{
  if (numEvents <= 0) {
    return;
  }

  struct dirmonitor_internal* monitor = monitor_ptr;
  char** path_list = eventPaths;

  SDL_LockMutex(monitor->lock);
  size_t total = 0;
  if (monitor->count == 0) {
    total = numEvents;
    monitor->changes = SDL_calloc(numEvents, sizeof(char*));
  } else {
    total = monitor->count + numEvents;
    monitor->changes = SDL_realloc(
      monitor->changes,
      sizeof(char*) * total
    );
  }
  for (size_t idx = monitor->count; idx < total; idx++) {
    size_t pidx = idx - monitor->count;
    monitor->changes[idx] = SDL_malloc(strlen(path_list[pidx])+1);
    strcpy(monitor->changes[idx], path_list[pidx]);
  }
  monitor->count = total;

  SDL_UnlockMutex(monitor->lock);
  if (total > 0)
    write(monitor->fds[1], "", 1);
}


int get_changes_dirmonitor(
  struct dirmonitor_internal* monitor,
  char* buffer,
  int buffer_size
) {
  char response[1];
  read(monitor->fds[0], response, 1);

  size_t results = 0;
  SDL_LockMutex(monitor->lock);
  results = monitor->count;
  SDL_UnlockMutex(monitor->lock);

  return results;
}


int translate_changes_dirmonitor(
  struct dirmonitor_internal* monitor,
  char* buffer,
  int buffer_size,
  int (*change_callback)(int, const char*, void*),
  void* L
) {
  SDL_LockMutex(monitor->lock);
  char **changes = monitor->changes;
  size_t count = monitor->count;
  monitor->changes = NULL;
  monitor->count = 0;
  SDL_UnlockMutex(monitor->lock);

  if (count > 0) {
    for (size_t i = 0; i < count; i++) {
      change_callback(strlen(changes[i]), changes[i], L);
      SDL_free(changes[i]);
    }
    SDL_free(changes);
  }
  return 0;
}


int add_dirmonitor(struct dirmonitor_internal* monitor, const char* path) {
  stop_monitor_stream(monitor);
  FSEventStreamContext context = {
    .info = monitor,
    .retain = NULL,
    .release = NULL,
    .copyDescription = NULL,
    .version = 0
  };

  CFStringRef paths[] = { CFStringCreateWithCString(NULL, path, kCFStringEncodingUTF8) };
  if (!paths[0]) return -1;

  CFArrayRef paths_array = CFArrayCreate(NULL, (const void **)&paths, 1, &kCFTypeArrayCallBacks);
  CFRelease(paths[0]);
  if (!paths_array) return -1;

  monitor->stream = FSEventStreamCreate(
    NULL,
    stream_callback,
    &context,
    paths_array,
    kFSEventStreamEventIdSinceNow,
    0,
    kFSEventStreamCreateFlagNone
      | kFSEventStreamCreateFlagWatchRoot
      | kFSEventStreamCreateFlagFileEvents
  );
  CFRelease(paths_array);
  if (!monitor->stream) return -1;

  FSEventStreamSetDispatchQueue(monitor->stream, fs_event_queue);
  if (!FSEventStreamStart(monitor->stream)) {
    stop_monitor_stream(monitor);
    return -1;
  }

  return 1;
}


void remove_dirmonitor(struct dirmonitor_internal* monitor, int fd) {
  stop_monitor_stream(monitor);
}


int get_mode_dirmonitor() { return 1; }
