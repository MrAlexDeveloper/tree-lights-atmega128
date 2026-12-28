cmake_minimum_required(VERSION 3.20)

get_filename_component(PROJECT_NAME_AUTO "${CMAKE_CURRENT_SOURCE_DIR}" NAME)
project(${PROJECT_NAME_AUTO} C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

set(F_CPU 8000000UL)

if(WIN32)
    set(AVR_ROOT "E:/app/avr8")
    set(SCRIPT_EXT "bat")
else()
    set(AVR_ROOT "/home/user/app/avr/avr8")
    set(SCRIPT_EXT "sh")
endif()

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
add_avr_index_target(idx_christmas_tree   CHRISTMAS_TREE_LIGHTS)

# 2. Custom build & flash targets delegating to scripts/
function(add_avr_script_targets SUFFIX ARG_NAME)
    message("build_${SUFFIX} ${ARG_NAME}")
    add_custom_target(build_${SUFFIX}
            COMMAND "${SCRIPTS_DIR}/build.${SCRIPT_EXT}" ${ARG_NAME} verbose
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            COMMENT "Building [${ARG_NAME}] via scripts/build.${SCRIPT_EXT}..."
    )
    message("flash_${SUFFIX} ${ARG_NAME}")
    add_custom_target(flash_${SUFFIX}
            COMMAND "${SCRIPTS_DIR}/flash.${SCRIPT_EXT}" ${ARG_NAME} verbose
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            COMMENT "Flashing [${ARG_NAME}] via scripts/flash.${SCRIPT_EXT}..."
    )
endfunction()

add_avr_script_targets(test_leds  test_leds)
add_avr_script_targets(tree_lights  tree_lights)

add_custom_target(pack_release
    COMMAND "${SCRIPTS_DIR}/pack_release.${SCRIPT_EXT}"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Building firmware and packing local release ZIP..."
)

add_custom_target(publish_release
    COMMAND "${SCRIPTS_DIR}/pack_release.${SCRIPT_EXT}" publish
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Building, tagging and publishing release to GitHub..."
)

add_custom_target(clean_build
        COMMAND "${SCRIPTS_DIR}/clean.${SCRIPT_EXT}"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "Cleaning build directory..."
)
