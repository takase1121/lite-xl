# resources/cross/darwin-aarch64-osxcross-cmake.toolchain.cmake

set(CMAKE_SYSTEM_NAME Darwin)
set(CMAKE_SYSTEM_PROCESSOR arm64)
set(CMAKE_OSX_ARCHITECTURES arm64)
set(CMAKE_OSX_DEPLOYMENT_TARGET 11.0)

set(CMAKE_C_COMPILER aarch64-apple-darwin15-clang)
set(CMAKE_CXX_COMPILER aarch64-apple-darwin15-clang++)
set(CMAKE_OBJC_COMPILER aarch64-apple-darwin15-clang)
set(CMAKE_OBJCXX_COMPILER aarch64-apple-darwin15-clang++)
set(CMAKE_AR aarch64-apple-darwin15-ar)
set(CMAKE_STRIP aarch64-apple-darwin15-strip)
set(PKG_CONFIG_EXECUTABLE aarch64-apple-darwin15-pkg-config)

# Look for libraries and headers in the target SDK only
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)