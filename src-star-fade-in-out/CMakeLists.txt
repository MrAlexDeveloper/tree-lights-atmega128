cmake_minimum_required(VERSION 3.16)

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR avr)

set(AVR_TOOLCHAIN_DIR "E:/app/avr8/bin")

set(CMAKE_C_COMPILER   "${AVR_TOOLCHAIN_DIR}/avr-gcc.exe")
set(CMAKE_CXX_COMPILER "${AVR_TOOLCHAIN_DIR}/avr-g++.exe")
set(CMAKE_ASM_COMPILER "${AVR_TOOLCHAIN_DIR}/avr-gcc.exe")
set(CMAKE_OBJCOPY      "${AVR_TOOLCHAIN_DIR}/avr-objcopy.exe")
SET(CMAKE_OBJDUMP      "${AVR_TOOLCHAIN_DIR}/avr-objdump")
set(CMAKE_SIZE         "${AVR_TOOLCHAIN_DIR}/avr-size.exe")


set(AVRDUDE "E:/app/avrdude-v8.1/avrdude.exe")

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

project(tree-lights-star-fade-in-out C CXX ASM)

#set(MCU "atmega128a")
set(MCU "atmega128")
set(F_CPU "8000000UL")

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Общие базовые флаги (без уровня оптимизации)
set(COMMON_FLAGS "-mmcu=${MCU} -DF_CPU=${F_CPU} -Wall -Wextra -ffunction-sections -fdata-sections")

set(CMAKE_C_FLAGS "${COMMON_FLAGS}")
set(CMAKE_CXX_FLAGS "${COMMON_FLAGS} -fno-exceptions -fno-rtti")
set(CMAKE_ASM_FLAGS "-mmcu=${MCU} -x assembler-with-cpp")

set(CMAKE_C_FLAGS_DEBUG "-Og -g3")
set(CMAKE_CXX_FLAGS_DEBUG "-Og -g3")

set(CMAKE_C_FLAGS_RELEASE "-Os -DNDEBUG")
set(CMAKE_CXX_FLAGS_RELEASE "-Os -DNDEBUG")

set(CMAKE_EXE_LINKER_FLAGS "-mmcu=${MCU} -Wl,--gc-sections -Wl,-Map=${PROJECT_NAME}.map")

set(SOURCES main.c)

add_executable(${PROJECT_NAME}.elf ${SOURCES})

target_include_directories(${PROJECT_NAME}.elf PRIVATE include)

# Post-build: generating .hex, .eep and printing memory usage statistics
#SET(AVR_SIZE_FORMAT avr)
SET(AVR_SIZE_FORMAT berkeley)
add_custom_command(TARGET ${PROJECT_NAME}.elf POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O ihex -R .eeprom ${PROJECT_NAME}.elf ${PROJECT_NAME}.hex
        COMMAND ${CMAKE_OBJCOPY} -O ihex -j .eeprom --set-section-flags=.eeprom="alloc,load" --change-section-lma .eeprom=0 ${PROJECT_NAME}.elf ${PROJECT_NAME}.eep
        COMMAND ${CMAKE_OBJDUMP} -d ${PROJECT_NAME}.elf > dump.lss
        COMMAND ${CMAKE_SIZE} --format=${AVR_SIZE_FORMAT} ${PROJECT_NAME}.elf
        COMMENT "Generating HEX file and checking memory usage..."
)

# setup flashing (avrdude + USBasp)
set(PROGRAMMER usbasp)

# For avrdude the chip name is written as m128 (suitable for ATmega128 and ATmega128A)
set(AVRDUDE_MCU m128)

add_custom_target(flash
    COMMAND ${AVRDUDE} -c ${PROGRAMMER} -p ${AVRDUDE_MCU} -U flash:w:${PROJECT_NAME}.hex:i
    DEPENDS ${PROJECT_NAME}.elf
    COMMENT "Programming Flash memory via ${PROGRAMMER}..."
)

#add_custom_target(eeprom
#    COMMAND ${AVRDUDE} -c ${PROGRAMMER} -p ${AVRDUDE_MCU} -U eeprom:w:${PROJECT_NAME}.eep:i
#    DEPENDS ${PROJECT_NAME}.elf
#    COMMENT "Programming EEPROM via ${PROGRAMMER}..."
#)
