cmake_minimum_required(VERSION 3.20)

if(WIN32)
    set(AVR_ROOT "E:/app/avr8")
    set(SCRIPT_EXT "bat")
    set(CMAKE_C_COMPILER   "${AVR_ROOT}/bin/avr-gcc.exe")
    set(CMAKE_CXX_COMPILER "${AVR_ROOT}/bin/avr-g++.exe")
    set(CMAKE_ASM_COMPILER "${AVR_ROOT}/bin/avr-gcc.exe")
else()
    set(AVR_ROOT "/home/user/app/avr/avr8")
    set(SCRIPT_EXT "sh")
    set(CMAKE_C_COMPILER   "${AVR_ROOT}/bin/avr-gcc")
    set(CMAKE_CXX_COMPILER "${AVR_ROOT}/bin/avr-g++")
    set(CMAKE_ASM_COMPILER "${AVR_ROOT}/bin/avr-gcc")
endif()

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

get_filename_component(PROJECT_NAME_AUTO "${CMAKE_CURRENT_SOURCE_DIR}" NAME)
project(${PROJECT_NAME_AUTO} C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

set(F_CPU 8000000UL)

set(SCRIPTS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/scripts")

# Index only AVR sources inside src/ (exclude simulator/ and stuff/)
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*.S"
)

# 1. Dummy targets for CLion code indexing & macro highlighting
function(add_avr_index_target TARGET_NAME MACRO_NAME)
    message("${TARGET_NAME} ${MACRO_NAME}")
    add_executable(${TARGET_NAME} EXCLUDE_FROM_ALL ${SOURCES})
    target_compile_definitions(${TARGET_NAME} PRIVATE __AVR_ATmega128__ F_CPU=${F_CPU} ${MACRO_NAME})
    target_compile_options(${TARGET_NAME} PRIVATE -Wall -Wextra)
    target_include_directories(${TARGET_NAME} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${AVR_ROOT}/avr/include"
    )
endfunction()

add_avr_index_target(idx_test_leds        TEST_LEDS)
add_avr_index_target(idx_christmas_tree   TREE_LIGHTS)

# 2. Custom build & flash targets delegating to scripts/
function(add_avr_script_targets ARG_NAME)
    message("build ${ARG_NAME}")
    add_custom_target(build
            COMMAND "${SCRIPTS_DIR}/build.${SCRIPT_EXT}" ${ARG_NAME} verbose
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            COMMENT "Building [${ARG_NAME}] via scripts/build.${SCRIPT_EXT}..."
    )
    message("flash ${ARG_NAME}")
    add_custom_target(flash
            COMMAND "${SCRIPTS_DIR}/flash.${SCRIPT_EXT}" ${ARG_NAME} verbose
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            COMMENT "Flashing [${ARG_NAME}] via scripts/flash.${SCRIPT_EXT}..."
    )
endfunction()

add_avr_script_targets(tree_lights)

add_custom_target(clean_all
        COMMAND "${SCRIPTS_DIR}/clean.${SCRIPT_EXT}"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "Cleaning build directory..."
)
