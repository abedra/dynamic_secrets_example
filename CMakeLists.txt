cmake_minimum_required(VERSION 3.24)
project(dynamic_secrets_example LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_SHARED_LIBS "Build dependencies as shared libraries" OFF)
find_package(nlohmann_json CONFIG REQUIRED)

include(FetchContent)
FetchContent_Declare(
  libvault
  URL https://codeload.github.com/abedra/libvault/tar.gz/refs/tags/1.0.0
  URL_HASH SHA256=32b245ae418c3405cf17dcfde56034f35deeca874b3c4e8497511caf8e885f9c
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
# The Ubuntu 26.04 libpqxx 7.10.0 package can crash during shutdown.
# 7.10.7 includes the upstream fixes and retains C++17 support.
# https://github.com/jtv/libpqxx/issues/1195
FetchContent_Declare(
  libpqxx
  URL https://codeload.github.com/jtv/libpqxx/tar.gz/refs/tags/7.10.7
  URL_HASH SHA256=8c09cf20d57695621376f34d6da24c2c40c28408ab3b7ca92dc661ff9ad4b906
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(libvault libpqxx)

add_executable(main main.cpp)
target_link_libraries(main PRIVATE libvault::vault libpqxx::pqxx nlohmann_json::nlohmann_json)
target_compile_options(main PRIVATE -Wall -Wextra -Wpedantic)

include(CTest)
if(BUILD_TESTING)
  add_executable(config_test test/config_test.cpp)
  target_include_directories(config_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries(config_test PRIVATE nlohmann_json::nlohmann_json)
  target_compile_options(config_test PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME database_config COMMAND config_test)
endif()
