configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/version.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/version.h"
)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/thirdparty)

set(APP_RESOURCES "${CMAKE_CURRENT_SOURCE_DIR}/app.rc")

set(PROJECT_SOURCES
    main.cpp
    ui/mainwindow.cpp
    ui/mainwindow.h
    ui/mainwindow.ui
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(MiotLauncher
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        ${APP_RESOURCES}
        utils/accountsmanager.h utils/accountsmanager.cpp
        core/account.h core/account.cpp
        resources/resources.qrc
        ui/dialogs/createinstancewindow.h ui/dialogs/createinstancewindow.cpp ui/dialogs/createinstancewindow.ui
        network/downloader.h network/downloader.cpp
        ui/dialogs/downloaderprogressdialog.h ui/dialogs/downloaderprogressdialog.cpp ui/dialogs/downloaderprogressdialog.ui
        utils/minecraftlauncher.h utils/minecraftlauncher.cpp
    )

    target_include_directories(MiotLauncher PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")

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
            ${APP_RESOURCES}
        )
    endif()
endif()

target_link_libraries(MiotLauncher PRIVATE Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Network zlibstatic QuaZip::QuaZip)

set_target_properties(MiotLauncher PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER launcher.miot.ru
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
    OUTPUT_NAME "MiotLauncher"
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
