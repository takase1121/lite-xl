# resources/cross/darwin-aarch64-osxcross-cmake.toolchain.cmake

set(CMAKE_SYSTEM_NAME Darwin)
set(CMAKE_SYSTEM_PROCESSOR arm64)
set(CMAKE_OSX_ARCHITECTURES arm64)
set(CMAKE_OSX_DEPLOYMENT_TARGET 11.0)

find_program(OSX_CC NAMES arm64-apple-darwin24.5-clang REQUIRED)
find_program(OSX_CXX NAMES arm64-apple-darwin24.5-clang REQUIRED)
find_program(OSX_AR NAMES arm64-apple-darwin24.5-ar REQUIRED)
find_program(OSX_STRIP NAMES arm64-apple-darwin24.5-strip REQUIRED)

set(CMAKE_C_COMPILER "${OSX_CC}")
set(CMAKE_C_COMPILER_AR "${OSX_AR}")
set(CMAKE_CXX_COMPILER "${OSX_CXX}")
set(CMAKE_CXX_COMPILER_AR "${OSX_AR}")
set(CMAKE_OBJC_COMPILER "${OSX_CC}" )
set(CMAKE_OBJC_COMPILER_AR "${OSX_AR}" )
set(CMAKE_OBJCXX_COMPILER "${OSX_CXX}")
set(CMAKE_OBJCXX_COMPILER_AR "${OSX_AR}")
set(CMAKE_AR "${OSX_AR}")
set(CMAKE_STRIP "${OSX_STRIP}")
set(PKG_CONFIG_EXECUTABLE arm64-apple-darwin24.5-pkg-config)

# Look for libraries and headers in the target SDK only
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)