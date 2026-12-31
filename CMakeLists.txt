cmake_minimum_required(VERSION 3.16)
project(OpenRGBMchoseJet75Plugin LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt5 COMPONENTS Core Widgets Gui REQUIRED)

include(FetchContent)
FetchContent_Declare(
    hidapi
    GIT_REPOSITORY https://github.com
    GIT_TAG        hidapi-0.14.0
)
FetchContent_MakeAvailable(hidapi)

add_library(OpenRGBMchoseJet75Plugin SHARED
    MchoseJet75Plugin.cpp
    MchoseJet75Plugin.h
    OpenRGBPluginInterface.h
)

target_link_libraries(OpenRGBMchoseJet75Plugin PRIVATE
    Qt5::Core
    Qt5::Widgets
    Qt5::Gui
    hidapi::hidapi
)
