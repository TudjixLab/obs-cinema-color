cmake_minimum_required(VERSION 3.24)
project(tudjix-cinema-color VERSION 1.0.0 LANGUAGES CXX)
find_package(libobs CONFIG REQUIRED)
add_library(tudjix-cinema-color MODULE src/plugin.cpp)
target_link_libraries(tudjix-cinema-color PRIVATE OBS::libobs)
target_compile_features(tudjix-cinema-color PRIVATE cxx_std_20)
if(MSVC)
 target_compile_options(tudjix-cinema-color PRIVATE /utf-8)
endif()
install(TARGETS tudjix-cinema-color RUNTIME DESTINATION obs-plugins/64bit LIBRARY DESTINATION obs-plugins/64bit)
install(DIRECTORY data/ DESTINATION data/obs-plugins/tudjix-cinema-color)


if(WIN32)
    enable_language(RC)
    target_sources(tudjix-cinema-color PRIVATE
        resources/CinemaColor.rc
    )
    target_include_directories(tudjix-cinema-color PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/resources"
    )
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets)
target_link_libraries(tudjix-cinema-color PRIVATE Qt6::Widgets)