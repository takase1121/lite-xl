# resources/cross/darwin-x86_64-osxcross-cmake.toolchain.cmake
set(CMAKE_SYSTEM_NAME Darwin)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_OSX_ARCHITECTURES x86_64)
set(CMAKE_OSX_DEPLOYMENT_TARGET 10.11)

set(CMAKE_C_COMPILER x86_64-apple-darwin24.5-clang)
set(CMAKE_CXX_COMPILER x86_64-apple-darwin24.5-clang++)
set(CMAKE_OBJC_COMPILER x86_64-apple-darwin24.5-clang)
set(CMAKE_OBJCXX_COMPILER x86_64-apple-darwin24.5-clang++)
set(CMAKE_AR x86_64-apple-darwin24.5-ar)
set(CMAKE_STRIP x86_64-apple-darwin24.5-strip)
set(PKG_CONFIG_EXECUTABLE x86_64-apple-darwin24.5-pkg-config)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)