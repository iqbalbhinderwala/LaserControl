SET(CMAKE_SYSTEM_NAME Generic)
SET(CMAKE_C_COMPILER "${TOOLCHAIN_ROOT}/opt/xtensa-esp32-elf/bin/xtensa-esp32-elf-gcc.exe")
SET(CMAKE_CXX_COMPILER "${TOOLCHAIN_ROOT}/opt/xtensa-esp32-elf/bin/xtensa-esp32-elf-g++.exe")

if(EXISTS "$ENV{TOOLCHAIN_ROOT}/Qt/v5-CMake/Qt5Cross.cmake")
	include("$ENV{TOOLCHAIN_ROOT}/Qt/v5-CMake/Qt5Cross.cmake")
endif()
