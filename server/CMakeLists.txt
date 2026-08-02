include(FetchContent)

set(HTTPLIB_REQUIRE_OPENSSL OFF CACHE BOOL "" FORCE)
set(HTTPLIB_REQUIRE_ZLIB    OFF CACHE BOOL "" FORCE)
set(HTTPLIB_REQUIRE_BROTLI  OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG        v0.18.3
    GIT_SHALLOW    TRUE
)

set(JSON_BuildTests OFF CACHE INTERNAL "")
FetchContent_Declare(
    json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(httplib json)

# Pure, model-free redaction splicing -- linked into both pf-server and its test.
add_library(pf-server-redact STATIC redact.cpp)
target_include_directories(pf-server-redact PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(pf-server-redact PUBLIC pf nlohmann_json::nlohmann_json)
target_compile_options(pf-server-redact PRIVATE -Wall -Wextra)

add_executable(pf-server
    main.cpp
    http_server.cpp
    pf_service.cpp
)
target_link_libraries(pf-server PRIVATE pf pf-server-redact httplib::httplib nlohmann_json::nlohmann_json)
target_compile_options(pf-server PRIVATE -Wall -Wextra)
if (WIN32)
    target_link_libraries(pf-server PRIVATE ws2_32 crypt32)
endif()

if (PF_BUILD_TESTS)
    add_executable(test_server_redact tests/test_redact.cpp)
    target_link_libraries(test_server_redact PRIVATE pf-server-redact)
    target_compile_options(test_server_redact PRIVATE -Wall -Wextra)
    add_test(NAME test_server_redact COMMAND test_server_redact)
endif()
