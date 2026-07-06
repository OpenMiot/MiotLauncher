cmake_minimum_required(VERSION 3.5)

project(MiotLauncher VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/thirdparty)

set(PROJECT_SOURCES
        main.cpp
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(MiotLauncher
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        accountsmanager.h accountsmanager.cpp
        account.h account.cpp
        resources.qrc
    )
# Define target properties for Android with Qt 6 as:
#    set_property(TARGET MiotLauncher APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation
else()
    if(ANDROID)
        add_library(MiotLauncher SHARED
            ${PROJECT_SOURCES}
        )
# Define properties for Android with Qt 5 after find_package() calls as:
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(MiotLauncher
            ${PROJECT_SOURCES}
        )
    endif()
endif()

target_link_libraries(MiotLauncher PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

set_target_properties(MiotLauncher PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER my.example.com
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

install(TARGETS MiotLauncher
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(MiotLauncher)
endif()

# Автоматическое копирование Qt DLL для запуска программы
if(WIN32)
    # Ищем утилиту windeployqt в папке Qt
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt 
                 HINTS "${CMAKE_PREFIX_PATH}/bin")
                 
    if(WINDEPLOYQT_EXECUTABLE)
        # Настраиваем копирование библиотек после успешной сборки
        add_custom_command(TARGET MiotLauncher POST_BUILD
            COMMAND ${WINDEPLOYQT_EXECUTABLE} 
                    --no-compiler-runtime 
                    --verbose 1 
                    \"$<TARGET_FILE:MiotLauncher>\"
            COMMENT "Копирование библиотек Qt (windeployqt)..."
        )
    endif()
endif()