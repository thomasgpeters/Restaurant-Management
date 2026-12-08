cmake_minimum_required(VERSION 3.16)
project(RestaurantPOS VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ─── Find Wt libraries ──────────────────────────────────────────────────────
# Support both system-installed and locally-built Wt
find_library(WT_LIB wt HINTS /usr/local/lib /usr/lib)
find_library(WTHTTP_LIB wthttp HINTS /usr/local/lib /usr/lib)
find_library(WTDBO_LIB wtdbo HINTS /usr/local/lib /usr/lib)
find_library(WTDBO_SQLITE3_LIB wtdbosqlite3 HINTS /usr/local/lib /usr/lib)

find_path(WT_INCLUDE_DIR Wt/WApplication.h HINTS /usr/local/include /usr/include)

if(NOT WT_LIB OR NOT WTHTTP_LIB OR NOT WTDBO_LIB OR NOT WTDBO_SQLITE3_LIB)
    message(FATAL_ERROR "Could not find Wt libraries. "
        "Install Wt or set library paths with -DWT_LIB=...")
endif()

message(STATUS "Wt library:          ${WT_LIB}")
message(STATUS "WtHttp library:      ${WTHTTP_LIB}")
message(STATUS "WtDbo library:       ${WTDBO_LIB}")
message(STATUS "WtDbo SQLite3:       ${WTDBO_SQLITE3_LIB}")
message(STATUS "Wt includes:         ${WT_INCLUDE_DIR}")

# ─── SQLite3 ─────────────────────────────────────────────────────────────────
find_package(PkgConfig QUIET)
pkg_check_modules(SQLITE3 sqlite3)
if(NOT SQLITE3_FOUND)
    find_library(SQLITE3_LIBRARIES sqlite3)
    find_path(SQLITE3_INCLUDE_DIRS sqlite3.h)
endif()

# ─── libcurl (for RestApiService HTTP client) ────────────────────────────────
find_package(CURL REQUIRED)
find_package(nlohmann_json 3.2 REQUIRED)

# ─── Boost ───────────────────────────────────────────────────────────────────
find_package(Boost REQUIRED COMPONENTS filesystem thread)

# ─── Source files ────────────────────────────────────────────────────────────
# Wt-free core: ALS client, REST service, config, authentication. Shared by the app and the tests.
add_library(pos_core STATIC
    src/services/ApiClient.cpp
    src/services/RestApiService.cpp
    src/services/SiteConfig.cpp
    src/auth/AuthService.cpp
    src/auth/BcryptUtil.cpp
    src/auth/Roles.cpp
    src/auth/bcrypt/blowfish.cpp
)
target_include_directories(pos_core PUBLIC ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/src/auth)
target_link_libraries(pos_core PUBLIC CURL::libcurl nlohmann_json::nlohmann_json pthread)

set(SOURCES
    src/main.cpp
    src/services/ApiService.cpp
    src/services/LocalApiService.cpp
    src/ui/RestaurantApp.cpp
    src/widgets/ManagerView.cpp
    src/widgets/FrontDeskView.cpp
    src/widgets/MobileFrontDeskView.cpp
    src/widgets/KitchenView.cpp
)

# ─── Executable ──────────────────────────────────────────────────────────────
add_executable(restaurant_pos ${SOURCES})

target_include_directories(restaurant_pos PRIVATE
    ${SQLITE3_INCLUDE_DIRS}
    ${Boost_INCLUDE_DIRS}
    ${CURL_INCLUDE_DIRS}
    ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(restaurant_pos PRIVATE
    pos_core
    ${WT_LIB}
    ${WTHTTP_LIB}
    ${WTDBO_LIB}
    ${WTDBO_SQLITE3_LIB}
    ${SQLITE3_LIBRARIES}
    ${Boost_LIBRARIES}
    CURL::libcurl
    nlohmann_json::nlohmann_json
    pthread
)

# ─── Suppress warnings from Wt headers ───────────────────────────────────────
# Wt's WLogger.h uses deprecated sprintf; suppress across GCC and Clang.
# SYSTEM includes alone aren't enough on macOS Clang due to transitive headers.
target_include_directories(restaurant_pos SYSTEM PRIVATE
    ${WT_INCLUDE_DIR}
)
target_compile_options(restaurant_pos PRIVATE
    -Wno-deprecated-declarations
)

# ─── Copy resources to build directory ────────────────────────────────────────
add_custom_command(TARGET restaurant_pos POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/resources
        ${CMAKE_BINARY_DIR}/resources
    COMMENT "Copying resources to build directory"
)

# ─── Install ─────────────────────────────────────────────────────────────────
install(TARGETS restaurant_pos DESTINATION bin)
install(DIRECTORY resources/ DESTINATION share/restaurant_pos/resources)

# ─── Tests against a live ALS (no mocks) ────────────────────────────────────
# ALS_TEST_URL (default http://localhost:5656/api), optional ALS_AUTH_USER/PASS.
# They create and remove their own "zz-test" rows; point them at a scratch database.
option(BUILD_TESTS "Build the live ALS tests" OFF)
if(BUILD_TESTS)
    enable_testing()
    add_executable(live_als_test tests/live_als_test.cpp)
    target_link_libraries(live_als_test PRIVATE pos_core)
    add_test(NAME live_als COMMAND live_als_test)

    add_executable(auth_test tests/auth_test.cpp)
    target_link_libraries(auth_test PRIVATE pos_core)
    add_test(NAME auth COMMAND auth_test)
endif()
