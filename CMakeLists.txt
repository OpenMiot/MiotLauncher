cmake_minimum_required(VERSION 3.14)

project(MiotLauncher VERSION 0.0.2 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Network)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network)

include(FetchContent)

# --- 1. Скачиваем и собираем ZLIB ---
FetchContent_Declare(
    zlib
    GIT_REPOSITORY https://github.com/madler/zlib
    GIT_TAG        v1.3.2
)

# Переводим zlib в статический режим
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(zlib)

# Инициализируем переменные путей zlib_SOURCE_DIR и zlib_BINARY_DIR
FetchContent_GetProperties(zlib)

# Прописываем пути в кэш CMake, чтобы внутренний поиск QuaZip их гарантированно увидел
set(ZLIB_INCLUDE_DIR "${zlib_SOURCE_DIR};${zlib_BINARY_DIR}" CACHE PATH "Path to ZLIB includes" FORCE)
set(ZLIB_LIBRARY zlibstatic CACHE FILEPATH "Path to ZLIB library" FORCE)

# Создаем глобальный алиас для совместимости
if(NOT TARGET ZLIB::ZLIB)
    add_library(ZLIB::ZLIB ALIAS zlibstatic)
endif()


# --- 2. Настраиваем и скачиваем QuaZip ---
set(QUAZIP_USE_QT_ZLIB OFF CACHE BOOL "Use ZLIB from Qt" FORCE)
set(QUAZIP_QT_MAJOR_VERSION 6 CACHE STRING "Qt version to use")
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build static libraries" FORCE)

FetchContent_Declare(
    quazip
    GIT_REPOSITORY https://github.com/stachenov/quazip
    GIT_TAG        v1.7.2
)

FetchContent_MakeAvailable(quazip)

add_subdirectory(src)

install(TARGETS MiotLauncher
        BUNDLE DESTINATION .
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
