cmake_minimum_required(VERSION 3.16)

project(modstation VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(modstation
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/GameFolder.h
    src/GameFolder.cpp
    src/ModInfo.h
    src/ModInfo.cpp
    src/ModDetails.h
    src/ModDetails.cpp
    src/FileSource.h
    src/FileSource.cpp
    src/XmlDocument.h
    src/XmlDocument.cpp
    src/XmlPatch.h
    src/XmlPatch.cpp
    src/GameData.h
    src/GameData.cpp
    src/ModChanges.h
    src/ModChanges.cpp
    src/ChangesView.h
    src/ChangesView.cpp
)

target_include_directories(modstation PRIVATE src)
target_link_libraries(modstation PRIVATE Qt${QT_VERSION_MAJOR}::Widgets msxml6 ole32 oleaut32 shlwapi)

set_target_properties(modstation PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
)
