cmake_minimum_required(VERSION 3.24)

project(NBodySim VERSION 1.0.0 LANGUAGES CXX)

find_package(Threads REQUIRED)

option(NBodySim_BUILD_TESTS "Build NBodySim tests" ON)
option(NBodySim_FETCH_SFML "Fetch SFML 3 when it is not installed" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CTest)

find_package(SFML 3 COMPONENTS Graphics Window System QUIET)
if(NOT SFML_FOUND)
	if(NOT NBodySim_FETCH_SFML)
		message(FATAL_ERROR "SFML 3 was not found and NBodySim_FETCH_SFML is OFF")
	endif()

	include(FetchContent)
	set(BUILD_SHARED_LIBS ON)
	set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
	set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
	set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
	set(SFML_BUILD_TEST_SUITE OFF CACHE BOOL "" FORCE)
	set(SFML_BUILD_DOC OFF CACHE BOOL "" FORCE)

	FetchContent_Declare(
		SFML
		GIT_REPOSITORY https://github.com/SFML/SFML.git
		GIT_TAG 3.1.0
		GIT_SHALLOW TRUE
	)
	FetchContent_MakeAvailable(SFML)
endif()

set(NBodySim_SOURCES
	src/BarnesHutTree.cpp
	src/NbodySim.cpp
	src/Particle.cpp
	src/main.cpp
)

add_executable(NBodySim ${NBodySim_SOURCES})
target_include_directories(NBodySim PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(NBodySim PRIVATE SFML::Graphics SFML::Window SFML::System Threads::Threads)

if(MSVC)
	target_compile_options(NBodySim PRIVATE /W4)
else()
	target_compile_options(NBodySim PRIVATE -Wall -Wextra)
endif()

if(UNIX AND NOT APPLE)
	set_target_properties(NBodySim PROPERTIES INSTALL_RPATH "$ORIGIN/../lib")
endif()

if(NBodySim_BUILD_TESTS)
	enable_testing()
	add_executable(
		NBodySimTests
		tests/BarnesHutTreeTests.cpp
		src/BarnesHutTree.cpp
		src/Particle.cpp
	)
	target_include_directories(NBodySimTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
	target_link_libraries(NBodySimTests PRIVATE SFML::Graphics SFML::Window SFML::System Threads::Threads)
	add_test(NAME BarnesHutTreeTests COMMAND NBodySimTests)
endif()

install(TARGETS NBodySim RUNTIME DESTINATION bin)
install(DIRECTORY data/ DESTINATION data)
