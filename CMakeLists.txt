cmake_minimum_required(VERSION 3.24)
project(AutoPart VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets PrintSupport)
qt_standard_project_setup()
set(CMAKE_AUTORCC ON)

add_library(sqlite3 STATIC third_party/sqlite/sqlite3.c)
target_include_directories(sqlite3 PUBLIC third_party/sqlite)
target_compile_definitions(sqlite3 PRIVATE SQLITE_THREADSAFE=1 SQLITE_OMIT_LOAD_EXTENSION)

file(GLOB_RECURSE STORE_SOURCES CONFIGURE_DEPENDS src/sales/*.cpp src/storage/*.cpp)
add_library(trading_store STATIC ${STORE_SOURCES})
target_include_directories(trading_store PUBLIC src)
target_link_libraries(trading_store PRIVATE sqlite3)
target_compile_options(trading_store PRIVATE /W4 /utf-8 /permissive-)

file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS src/app/*.cpp src/app/*.h)
qt_add_executable(autopart WIN32 ${APP_SOURCES} src/app/app.qrc src/app/app.manifest)
target_include_directories(autopart PRIVATE src/app)
target_link_libraries(autopart PRIVATE trading_store Qt6::Widgets Qt6::PrintSupport dwmapi)
target_compile_definitions(autopart PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(autopart PRIVATE /W4 /utf-8 /permissive-)
