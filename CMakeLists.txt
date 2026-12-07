cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME lazik_kola_stm32)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here
    App/Src/app.c
    App/Src/app_clock.c
    App/Src/can_proto.c
    App/Src/cmd_timeout.c
    App/Src/drive_ctrl.c
    App/Src/drv_can.c
    App/Src/drv_led.c
    App/Src/drv_motor.c
    App/Src/hbridge.c
    App/Src/kinematics.c
    App/Src/motor_map.c
    App/Src/ring_buf.c
    App/Src/status_led.c
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
    App/Inc
)

# Ostrzeżenia traktowane jako błędy tylko w kodzie aplikacji (nie w HAL/CubeMX)
set_source_files_properties(
    App/Src/app.c App/Src/app_clock.c App/Src/can_proto.c App/Src/cmd_timeout.c App/Src/drive_ctrl.c
    App/Src/drv_can.c App/Src/drv_led.c App/Src/drv_motor.c App/Src/hbridge.c
    App/Src/kinematics.c App/Src/motor_map.c App/Src/ring_buf.c App/Src/status_led.c
    PROPERTIES COMPILE_OPTIONS "-Wextra;-Werror;-Wshadow;-Wdouble-promotion"
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)
