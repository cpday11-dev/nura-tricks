cmake_minimum_required(VERSION 3.22)
project(nura-tricks VERSION 1.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core
    Gui
    Qml
    Quick
    QuickControls2
    Svg
)

qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(nura-tricks
    main.cpp
    backend.h
    backend.cpp
)

qt_add_qml_module(nura-tricks
    URI NuraTricks
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    QML_FILES
        Main.qml
        AppCard.qml
    RESOURCES
        eco.nura.Tricks.svg
        app-antigravity.png
        app-chatgpt.png
        app-dsh-desktop.png
        app-steam.svg
)

target_link_libraries(nura-tricks PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Svg
)

install(TARGETS nura-tricks
    RUNTIME DESTINATION bin
)
