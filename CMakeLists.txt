cmake_minimum_required(VERSION 3.16)

project(hearts31
    VERSION 1.0.0
    DESCRIPTION "Hearts in the style of Microsoft Hearts from Windows 3.1"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(HEARTS_BUILD_TESTS "Build the test suite" ON)
option(HEARTS_SANITIZERS "Enable AddressSanitizer/UndefinedBehaviorSanitizer" OFF)
option(HEARTS_UI "Build the Qt Widgets application" ON)

if(HEARTS_SANITIZERS)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        message(WARNING "HEARTS_SANITIZERS is only supported with GCC or Clang")
    else()
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer
                            -fno-sanitize-recover=all)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

# The core engine (src/core) is pure C++20 and needs no Qt at all.
add_subdirectory(src/core)

# Qt 6 Widgets is required for the graphical application and the UI tests.
set(HEARTS_WANT_UI ${HEARTS_UI})
if(HEARTS_WANT_UI)
    find_package(Qt6 COMPONENTS Core Gui Widgets)
    if(NOT Qt6_FOUND)
        message(FATAL_ERROR "Qt6 (Core, Gui, Widgets) not found. Install the Qt 6 "
                            "development packages or configure with -DHEARTS_UI=OFF.")
    endif()
    enable_testing()
    add_subdirectory(src/ui)

    # Render the application icon at build time into the build tree; the install
    # rule below picks it up from ${CMAKE_CURRENT_BINARY_DIR}/packaging.
    if(TARGET hearts_icon)
        set(HEARTS_ICON_PNG ${CMAKE_CURRENT_BINARY_DIR}/packaging/hearts31.png)
        add_custom_command(
            OUTPUT ${HEARTS_ICON_PNG}
            COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/packaging
            COMMAND ${CMAKE_COMMAND} -E env QT_QPA_PLATFORM=offscreen
                    $<TARGET_FILE:hearts_icon> ${HEARTS_ICON_PNG}
            DEPENDS hearts_icon
            COMMENT "Generating packaging/hearts31.png")
        add_custom_target(hearts31_icon DEPENDS ${HEARTS_ICON_PNG})
        add_dependencies(hearts31 hearts31_icon)
    endif()
endif()

if(HEARTS_BUILD_TESTS)
    find_package(Qt6 COMPONENTS Core Gui Widgets Test)
    if(NOT Qt6_FOUND)
        message(FATAL_ERROR "Qt6 not found; required for the test suite")
    endif()
    enable_testing()
    add_subdirectory(tests)
endif()

include(GNUInstallDirs)
if(TARGET hearts31)
    install(TARGETS hearts31 RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES packaging/hearts31.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/packaging/hearts31.png"
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/512x512/apps OPTIONAL)
    install(FILES README.md DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/hearts31 OPTIONAL)
endif()