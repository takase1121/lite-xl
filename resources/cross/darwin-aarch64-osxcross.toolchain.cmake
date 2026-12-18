# resources/cross/darwin-aarch64-osxcross-cmake.toolchain.cmake

set(CMAKE_SYSTEM_NAME Darwin)
set(CMAKE_SYSTEM_PROCESSOR arm64)
set(CMAKE_OSX_ARCHITECTURES arm64)
set(CMAKE_OSX_DEPLOYMENT_TARGET 11.0)

set(CMAKE_C_COMPILER arm64-apple-darwin24.5-clang)
set(CMAKE_CXX_COMPILER arm64-apple-darwin24.5-clang++)
set(CMAKE_OBJC_COMPILER arm64-apple-darwin24.5-clang)
set(CMAKE_OBJCXX_COMPILER arm64-apple-darwin24.5-clang++)
set(CMAKE_AR arm64-apple-darwin24.5-ar)
set(CMAKE_STRIP arm64-apple-darwin24.5-strip)
set(PKG_CONFIG_EXECUTABLE arm64-apple-darwin24.5-pkg-config)

# Look for libraries and headers in the target SDK only
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)