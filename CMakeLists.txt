# CMakeList.txt : CMake project for CMakeProject Test, include source and define
# project specific logic here.
#
cmake_minimum_required (VERSION 3.8)

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("CMakeProjectTest")

# Enable vcpkg integration
set(CMAKE_TOOLCHAIN_FILE "C:/vcpkg/scripts/buildsystems/vcpkg.cmake" CACHE STRING "Vcpkg toolchain file")

find_package(Catch2 REQUIRED PATHS "C:/vcpkg/installed/x64-windows")

# Add source to this project's executable.
add_executable (tests 
source/CMakeProjectTest.cpp 
tests/Tests_main.cpp 
source/Utils.cpp 
source/Logger.cpp
source/SSTableReader.cpp 
source/SecondaryIndex.cpp 
source/MemTable.cpp 
source/Database.cpp)

target_link_libraries(tests PRIVATE Catch2::Catch2WithMain)

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET tests PROPERTY CXX_STANDARD 20)
endif()

# TODO: Add tests and install targets if needed.
