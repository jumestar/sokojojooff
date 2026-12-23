cmake_minimum_required(VERSION 3.16)
project(Sokojojo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

# SFML 2.x (le jeu n'est pas compatible avec SFML 3)
if(MINGW)
    set(SFML_STATIC_LIBRARIES TRUE)  # un seul .exe, sans DLL a fournir
endif()
find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)

add_library(sokojojo_core STATIC ai.cpp carte.cpp joueur.cpp)
target_include_directories(sokojojo_core PUBLIC ${CMAKE_SOURCE_DIR})
target_link_libraries(sokojojo_core PUBLIC sfml-graphics sfml-window sfml-system)
if(MINGW)
    # Intègre aussi les bibliothèques de g++ pour que le .exe marche sur un autre PC
    target_link_options(sokojojo_core PUBLIC -static)
endif()

add_executable(sokojojo main.cpp game.cpp menu.cpp)
target_link_libraries(sokojojo PRIVATE sokojojo_core)

# Place les ressources (et les DLL avec Visual Studio) à côté de l'exécutable
add_custom_command(TARGET sokojojo POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/res $<TARGET_FILE_DIR:sokojojo>/res)
if(WIN32 AND NOT MINGW)
    foreach(lib sfml-graphics sfml-window sfml-system)
        add_custom_command(TARGET sokojojo POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:${lib}> $<TARGET_FILE_DIR:sokojojo>)
    endforeach()
endif()

enable_testing()
add_executable(test_niveaux tests/test_niveaux.cpp)
target_link_libraries(test_niveaux PRIVATE sokojojo_core)
add_dependencies(test_niveaux sokojojo)  # pour que les DLL soient copiées
add_test(NAME niveaux COMMAND test_niveaux WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
