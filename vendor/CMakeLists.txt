add_subdirectory(nlohmann_json)

set(ZLIB_INSTALL ON)
set(ZLIB_BUILD_TESTING OFF)
set(ZLIB_BUILD_STATIC ON)
set(ZLIB_BUILD_SHARED OFF)
add_subdirectory(zlib)

# forces libzip to link to vendored static zlib
if(NOT TARGET ZLIB::ZLIB)
    add_library(ZLIB::ZLIB ALIAS zlibstatic)
endif()
set(ZLIB_INCLUDE_DIR "${zlib_SOURCE_DIR};${zlib_BINARY_DIR}" CACHE PATH "" FORCE)
set(ZLIB_LIBRARY zlibstatic CACHE STRING "" FORCE)

export(TARGETS zlibstatic NAMESPACE ZLIB:: FILE "${zlib_BINARY_DIR}/zlib-targets.cmake")

# suppress minimum version error caused by libzip
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)

set(LIBZIP_DO_INSTALL ON)
set(BUILD_REGRESS OFF)
set(BUILD_EXAMPLES OFF)

set(ENABLE_COMMONCRYPTO OFF)
set(ENABLE_GNUTLS OFF)
set(ENABLE_MBEDTLS OFF)
set(ENABLE_OPENSSL OFF)
set(ENABLE_WINDOWS_CRYPTO OFF)
set(ENABLE_BZIP2 OFF)
set(ENABLE_LZMA OFF)
set(ENABLE_ZSTD OFF)

add_subdirectory(libzip)

unset(CMAKE_POLICY_VERSION_MINIMUM)
unset(CMAKE_POLICY_DEFAULT_CMP0077)

unset(BUILD_REGRESS)
unset(BUILD_EXAMPLES)

unset(ENABLE_CRYPTO)
unset(ENABLE_GNUTLS)
unset(ENABLE_MBEDTLS)
unset(ENABLE_OPENSSL)
unset(ENABLE_WINDOWS_CRYPTO)
unset(ENABLE_BZIP2)
unset(ENABLE_LZMA)
unset(ENABLE_ZSTD)

# set paths for libzippp
set(LIBZIP_INCLUDE_DIR "${libzip_SOURCE_DIR}/lib" CACHE PATH "" FORCE)
set(LIBZIP_LIBRARY zip CACHE STRING "" FORCE)
set(_libzip_pkgcfg "${libzip_BINARY_DIR}/libzip.pc" CACHE FILEPATH "" FORCE)

#set(LIBZIPPP_CMAKE_CONFIG_MODE ON)
add_subdirectory(libzippp)

# libzippp uses std::basic_string<libzippp_uint8>, which libc++ deprecates. Treat its headers as
# system headers so the warning stays out of code that includes them, and silence it when
# building libzippp itself, along with the Clang-only nullability annotations in libzip's zip.h.
get_target_property(_libzippp_includes libzippp INTERFACE_INCLUDE_DIRECTORIES)
set_target_properties(libzippp PROPERTIES
    INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${_libzippp_includes}"
)
unset(_libzippp_includes)

target_compile_options(libzippp PRIVATE
    $<$<CXX_COMPILER_ID:Clang,AppleClang,GNU>:-Wno-deprecated-declarations>
    $<$<CXX_COMPILER_ID:Clang,AppleClang>:-Wno-nullability-extension>
)
