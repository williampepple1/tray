cmake_minimum_required(VERSION 3.16)

project(QtTrayManager VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_standard_project_setup()

include(GNUInstallDirs)

set(PROJECT_SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.h
    src/TrayController.cpp
    src/TrayController.h
    src/WindowPickerDialog.cpp
    src/WindowPickerDialog.h
    src/window/WindowManager.h
    src/window/UnsupportedWindowManager.h
)

if(WIN32)
    list(APPEND PROJECT_SOURCES
        src/window/WindowsWindowManager.cpp
        src/window/WindowsWindowManager.h
    )

    if(MSVC)
        enable_language(RC)
        list(APPEND PROJECT_SOURCES resources/branding/app.rc)
    else()
        get_filename_component(_mingw_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
        file(TO_NATIVE_PATH "${_mingw_bin}" _mingw_bin_native)
        set(_app_rc "${CMAKE_CURRENT_SOURCE_DIR}/resources/branding/app.rc")
        set(_ico "${CMAKE_CURRENT_SOURCE_DIR}/resources/branding/app.ico")
        set(_rc_obj "${CMAKE_CURRENT_BINARY_DIR}/QtTrayManager_app.rc.obj")
        add_custom_command(
            OUTPUT "${_rc_obj}"
            COMMAND "${CMAKE_COMMAND}" -E env "PATH=${_mingw_bin_native}\;$ENV{PATH}"
                    "${_mingw_bin}/windres.exe"
                    "-i" "${_app_rc}"
                    "-o" "${_rc_obj}"
            DEPENDS "${_app_rc}" "${_ico}"
            COMMENT "Compile Windows executable icon resource"
            VERBATIM)
        list(APPEND PROJECT_SOURCES "${_rc_obj}")
    endif()
endif()

list(APPEND PROJECT_SOURCES resources/app_resources.qrc)

qt_add_executable(QtTrayManager
    WIN32
    ${PROJECT_SOURCES}
)

target_link_libraries(QtTrayManager PRIVATE Qt6::Widgets)

if(WIN32)
    target_link_libraries(QtTrayManager PRIVATE user32)
endif()

install(TARGETS QtTrayManager
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    BUNDLE DESTINATION .
)

if(WIN32)
    qt_generate_deploy_app_script(
        TARGET QtTrayManager
        OUTPUT_SCRIPT qt_deploy_script
        NO_UNSUPPORTED_PLATFORM_ERROR
    )
    install(SCRIPT ${qt_deploy_script})
endif()

if(WIN32)
    set(CPACK_PACKAGE_NAME "QtTrayManager")
    set(CPACK_PACKAGE_VENDOR "TrayManager")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Tray helper to hide running apps from the Windows taskbar")
    set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(CPACK_PACKAGE_INSTALL_DIRECTORY "QtTrayManager")
    set(CPACK_PACKAGE_EXECUTABLES "QtTrayManager;Qt Tray Manager")
    set(CPACK_PACKAGE_FILE_NAME "${CPACK_PACKAGE_NAME}-${PROJECT_VERSION}-win64")

    # ZIP needs no external tools (always available).
    set(CPACK_GENERATOR "ZIP")

    find_program(NSIS_MAKENSIS NAMES makensis
        PATHS
            "$ENV{ProgramFiles}/NSIS"
            "C:/Program Files (x86)/NSIS"
            "C:/Program Files/NSIS"
        DOC "NSIS makensis.exe"
    )
    if(NOT NSIS_MAKENSIS)
        find_program(NSIS_MAKENSIS NAMES makensis DOC "NSIS makensis.exe")
    endif()
    if(NSIS_MAKENSIS)
        list(APPEND CPACK_GENERATOR "NSIS")
    endif()

    set(CPACK_NSIS_PACKAGE_NAME "Qt Tray Manager")
    set(CPACK_NSIS_DISPLAY_NAME "Qt Tray Manager")
    set(CPACK_NSIS_CONTACT "${CPACK_PACKAGE_VENDOR}")
    set(CPACK_NSIS_INSTALL_ROOT "$PROGRAMFILES64")
    set(CPACK_NSIS_MANIFEST_DPI_AWARE ON)

    set(_brand_icon "${CMAKE_CURRENT_SOURCE_DIR}/resources/branding/app.ico")
    if(EXISTS "${_brand_icon}")
        set(CPACK_NSIS_MUI_ICON "${_brand_icon}")
        set(CPACK_NSIS_MUI_UNIICON "${_brand_icon}")
    endif()

    # Optional MSI via WiX v3 (candle/light); append only when installed.
    if(DEFINED ENV{WIX} AND NOT CPACK_WIX_ROOT)
        file(TO_CMAKE_PATH "$ENV{WIX}" CPACK_WIX_ROOT)
    endif()
    if(NOT CPACK_WIX_ROOT)
        find_program(WIX_CANDLE NAMES candle PATH_SUFFIXES bin DOC "WiX Toolset candle.exe")
        if(WIX_CANDLE)
            get_filename_component(_wix_bin "${WIX_CANDLE}" DIRECTORY)
            get_filename_component(CPACK_WIX_ROOT "${_wix_bin}" DIRECTORY)
        endif()
    endif()
    if(CPACK_WIX_ROOT)
        list(APPEND CPACK_GENERATOR "WIX")
        set(CPACK_WIX_UPGRADE_GUID "E8F4B3D2-1C90-4E7A-B9D6-3F2E8A1B7C4D")
        if(EXISTS "${_brand_icon}")
            set(CPACK_WIX_PRODUCT_ICON "${_brand_icon}")
        endif()
    endif()
endif()

include(CPack)
