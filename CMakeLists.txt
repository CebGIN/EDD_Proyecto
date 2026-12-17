cmake_minimum_required(VERSION 3.16)
project(EDD_Proyecto LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

# GuayabaTUIEngine v1.4.0-alpha (public repo). For off-line builds, pass
# -DFETCHCONTENT_SOURCE_DIR_GUAYABATUIENGINE=/path/to/local/checkout.
FetchContent_Declare(
    GuayabaTUIEngine
    GIT_REPOSITORY https://github.com/CebGIN/GuayabaTUIEngine.git
    GIT_TAG v1.4.0-alpha
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(GuayabaTUIEngine)

set(SOURCES
    src/main.cpp
    src/csvReader/csvReader.cpp
    src/mafiaFamily/mafiaTree.cpp
)

add_executable(mafia_system ${SOURCES})

target_include_directories(mafia_system PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/external
)

target_link_libraries(mafia_system PRIVATE GuayabaTUIEngine::GuayabaTUIEngine)
