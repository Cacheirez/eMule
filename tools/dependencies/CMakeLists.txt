cmake_minimum_required(VERSION 3.20)
project(EmulePinnedDependencies LANGUAGES C CXX)
get_filename_component(EMULE_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_compile_options(/Zi)

set(ENABLE_PROGRAMS OFF CACHE BOOL "" FORCE)
set(ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(GEN_FILES ON CACHE BOOL "" FORCE)
set(USE_SHARED_MBEDTLS_LIBRARY OFF CACHE BOOL "" FORCE)
set(USE_STATIC_MBEDTLS_LIBRARY ON CACHE BOOL "" FORCE)
add_subdirectory("${EMULE_ROOT}/mbedtls" mbedtls)

set(UPNPC_BUILD_STATIC ON CACHE BOOL "" FORCE)
set(UPNPC_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(UPNPC_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(UPNPC_BUILD_SAMPLE OFF CACHE BOOL "" FORCE)
add_subdirectory("${EMULE_ROOT}/miniupnpc" miniupnpc)

set(ZLIB_BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(ZLIB_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(ZLIB_BUILD_STATIC ON CACHE BOOL "" FORCE)
add_subdirectory("${EMULE_ROOT}/zlib" zlib)

# Source selection from the original id3lib 3.8.3 Win32 project, no demo/tool code.
file(STRINGS "${EMULE_ROOT}/id3lib/prj/id3lib.dsp" id3_sources REGEX "^SOURCE=.*\\.cpp$")
set(id3_files "")
foreach(line IN LISTS id3_sources)
  string(REPLACE "SOURCE=..\\" "" line "${line}")
  string(REPLACE "\\" "/" line "${line}")
  list(APPEND id3_files "${EMULE_ROOT}/id3lib/${line}")
endforeach()
add_library(id3lib STATIC ${id3_files})
target_include_directories(id3lib PRIVATE "${EMULE_ROOT}/id3lib" "${EMULE_ROOT}/id3lib/include" "${EMULE_ROOT}/id3lib/include/id3" "${EMULE_ROOT}/zlib" "${CMAKE_CURRENT_BINARY_DIR}/zlib")
target_compile_definitions(id3lib PRIVATE WIN32 _WINDOWS HAVE_CONFIG_H HAVE_ZLIB ID3LIB_LINKOPTION=1)

# The library's own Static Unicode project uses these same implementation files.
set(CMAKE_MFC_FLAG 1)
file(GLOB resizable_files CONFIGURE_DEPENDS "${EMULE_ROOT}/resizablelib/*.cpp")
add_library(resizablelib STATIC ${resizable_files})
target_compile_definitions(resizablelib PRIVATE UNICODE _UNICODE)

# Windows Unicode paths are expected by the original eMule tag. Keep the public
# narrow TLS API intact and add overloads to the same static dependency bundle.
set(CMAKE_MFC_FLAG 0)
add_library(emule_tls_windows_compat STATIC WindowsTlsCompat.cpp)
target_link_libraries(emule_tls_windows_compat PRIVATE MbedTLS::mbedtls)
target_include_directories(emule_tls_windows_compat PRIVATE
  "${EMULE_ROOT}/mbedtls/tf-psa-crypto/drivers/builtin/include")

# Explicit target: build/run only for the authorised isolated functional check.
add_executable(emule_tls_file_test EXCLUDE_FROM_ALL ../diagnostics/tls_file_test.cpp)
target_link_libraries(emule_tls_file_test PRIVATE emule_tls_windows_compat MbedTLS::mbedtls bcrypt)
target_compile_features(emule_tls_file_test PRIVATE cxx_std_14)

# Resolve actual target outputs; recursive filename searches can see intermediates.
file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/emule-libraries-$<CONFIG>.txt" CONTENT
"id3lib=$<TARGET_FILE:id3lib>
resizablelib=$<TARGET_FILE:resizablelib>
miniupnpc=$<TARGET_FILE:libminiupnpc-static>
zlib=$<TARGET_FILE:zlibstatic>
mbedtls=$<TARGET_FILE:mbedtls>
mbedx509=$<TARGET_FILE:mbedx509>
tfpsacrypto=$<TARGET_FILE:tfpsacrypto>
windowscompat=$<TARGET_FILE:emule_tls_windows_compat>
")
