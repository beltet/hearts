# The Qt Widgets application. Depends on the pure-C++ engine (hearts_core).

add_executable(hearts31
    main.cpp
    mainwindow.cpp
    gameboard.cpp
    cardpainter.cpp)

target_link_libraries(hearts31 PRIVATE
    hearts_core
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets)

target_compile_features(hearts31 PRIVATE cxx_std_20)

# Build-time tool that renders the application icon (packaging/hearts31.png).
# It reuses the programmatic card artwork, so it only needs Qt Gui.
add_executable(hearts_icon
    ${CMAKE_CURRENT_SOURCE_DIR}/../tools/icongen.cpp
    cardpainter.cpp)

target_link_libraries(hearts_icon PRIVATE Qt6::Gui)

target_compile_features(hearts_icon PRIVATE cxx_std_20)

target_include_directories(hearts_icon PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../core)

# --- Translations -----------------------------------------------------------
# lupdate extracts tr() strings from the target sources into the .ts file,
# lrelease compiles it to a .qm, and the catalog is embedded as a Qt resource
# under :/i18n/<name>.qm (matching the runtime loader in MainWindow).
find_package(Qt6 REQUIRED COMPONENTS LinguistTools)

qt_add_translations(hearts31
    TS_FILES ${CMAKE_CURRENT_SOURCE_DIR}/translations/hearts_sv.ts
    RESOURCE_PREFIX "/i18n")