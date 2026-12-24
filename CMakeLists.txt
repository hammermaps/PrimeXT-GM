cmake_minimum_required(VERSION 3.19)

set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_CURRENT_SOURCE_DIR}/cmake/")

cmake_policy(SET CMP0091 NEW)

include(VcpkgIntegration)
include(VcpkgAndroid)

option(BUILD_CLIENT "Build client library" ON)
option(BUILD_SERVER "Build server library" ON)
option(BUILD_UTILS "Build developer utilities (map/models compilers, etc.)" ON)
option(BUILD_GAME_LAUNCHER "Build game launcher executable" ON)
option(ENABLE_PHYSX "Enable PhysX support" ON)
option(ENABLE_ASAN "Enable AddressSanitizer globally" OFF)
option(ENABLE_STATIC_CRT_LINKING "Enable static runtime linking for project targets" ON)
option(ENABLE_TRACY_PROFILER "Enable Tracy profiler integration" OFF)
set(GAMEDIR "primext" CACHE STRING "Game directory name")
set(SERVER_INSTALL_DIR "bin" CACHE STRING "Server library path relative to game directory")
set(CLIENT_INSTALL_DIR "bin" CACHE STRING "Client library path relative to game directory")
set(UTILS_INSTALL_DIR "devkit" CACHE STRING "Utilities path relative to game directory")
set(SERVER_LIBRARY_NAME "server" CACHE STRING "Library name for Linux/MacOS/Windows")
set(CMAKE_CXX_STANDARD 17)

if(BUILD_CLIENT)
	list(APPEND VCPKG_MANIFEST_FEATURES "client")
endif()

if(BUILD_SERVER)
	list(APPEND VCPKG_MANIFEST_FEATURES "server")
	if(ENABLE_PHYSX)
		list(APPEND VCPKG_MANIFEST_FEATURES "physx")
	endif()
endif()

if(BUILD_UTILS)
	list(APPEND VCPKG_MANIFEST_FEATURES "utils")
endif()

project(PrimeXT)

if(MSVC AND CMAKE_GENERATOR MATCHES "Ninja")
	# Ninja parses /showIncludes output verbatim. A configure/build language
	# mismatch silently loses header dependencies, leaving stale objects after
	# shared renderer layouts change. Preserve any user compiler launcher.
	set(CMAKE_CL_SHOWINCLUDES_PREFIX "Note: including file: ")
	foreach(language C CXX)
		list(PREPEND CMAKE_${language}_COMPILER_LAUNCHER
			"${CMAKE_COMMAND}" "-E" "env" "VSLANG=1033")
	endforeach()
endif()

# Xash3D FWGS Library Naming Scheme compliance
# Documentation: https://github.com/FWGS/xash3d-fwgs/blob/master/Documentation/library-naming.md
include(LibraryNaming)

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
	message(STATUS "Building for 64-bit")
else()
	message(STATUS "Building for 32-bit")
endif()

# get current git commit short hash at build time
find_package(Git QUIET)

set(GENERATED_BUILD_INFO "${CMAKE_BINARY_DIR}/build_info_gen.h")

add_custom_target(build_info ALL
	COMMAND ${CMAKE_COMMAND}
		-DSOURCE_DIR=${CMAKE_SOURCE_DIR}
		-DGIT_EXECUTABLE=${GIT_EXECUTABLE}
		-DOUTPUT_FILE=${GENERATED_BUILD_INFO}
		-P ${CMAKE_SOURCE_DIR}/cmake/GenerateBuildInfo.cmake
	WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
	COMMENT "Updating build info"
	VERBATIM
)

include_directories(${CMAKE_BINARY_DIR})

# PXWM world-format support shared by developer tools (Phase 2 prototype).
find_package(lz4 CONFIG REQUIRED)
# Dependency-free C PXWM metadata reader for engine/game adapters.
add_library(pxwm_meta STATIC
	"${CMAKE_SOURCE_DIR}/common/worldformat/pxwm_meta.c"
)
target_include_directories(pxwm_meta PUBLIC "${CMAKE_SOURCE_DIR}/common")
if(NOT MSVC)
	target_compile_options(pxwm_meta PRIVATE -fvisibility=hidden -Wall -Wextra)
else()
	target_compile_options(pxwm_meta PRIVATE /W4)
endif()

add_library(pxwm_format STATIC
	"${CMAKE_SOURCE_DIR}/common/worldformat/pxwm.cpp"
)
target_include_directories(pxwm_format PUBLIC "${CMAKE_SOURCE_DIR}/common")
target_link_libraries(pxwm_format PUBLIC lz4::lz4)
target_compile_features(pxwm_format PUBLIC cxx_std_17)
if(NOT MSVC)
	target_compile_options(pxwm_format PRIVATE -fno-exceptions -fvisibility=hidden -Wall -Wextra)
else()
	target_compile_options(pxwm_format PRIVATE /W4)
endif()

# PXWM headless runtime prototype (load/transform/trace/reference render).
add_library(pxwm_runtime STATIC
	"${CMAKE_SOURCE_DIR}/common/worldformat/pxwm_runtime.cpp"
	"${CMAKE_SOURCE_DIR}/common/worldformat/pxwm_c_api.cpp"
)
target_include_directories(pxwm_runtime PUBLIC "${CMAKE_SOURCE_DIR}/common")
target_link_libraries(pxwm_runtime PUBLIC pxwm_format)
target_compile_features(pxwm_runtime PUBLIC cxx_std_17)
if(NOT MSVC)
	target_compile_options(pxwm_runtime PRIVATE -fno-exceptions -fvisibility=hidden -Wall -Wextra)
else()
	target_compile_options(pxwm_runtime PRIVATE /W4)
endif()

# Shared PrimeXT targets (client/server) link these static libraries; they
# must be position-independent.
foreach(_pxwm_target pxwm_meta pxwm_format pxwm_runtime)
	set_target_properties(${_pxwm_target} PROPERTIES POSITION_INDEPENDENT_CODE ON)
endforeach()

# multithreaded build flag for MSVC
add_compile_options($<$<CXX_COMPILER_ID:MSVC>:/MP>) 

# these should be BEFORE any add_library/add_executable calls
if(NOT MSVC)
	#add_compile_options(-Wempty-body) # GCC/Clang flag
	add_compile_options(-Wreturn-type) # GCC/Clang flag
	add_compile_options(-Wno-invalid-offsetof)
	add_compile_options(-Wno-conversion-null)
	# CBaseEntity::operator new and the allocator of the tools zero the memory before
	# the constructor runs. GCC removes that as a dead store when optimizing.
	if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
		add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-fno-lifetime-dse>)
	endif()
else()
	add_definitions(-D_CRT_SILENCE_NONCONFORMING_TGMATH_H)
endif()

# enable AddressSanitizer globally for all subprojects
if(ENABLE_ASAN)
	if(MSVC)
		add_compile_options(/fsanitize=address)
	else()
		add_compile_options(-fsanitize=address)
		add_link_options(-fsanitize=address)
	endif()
endif()

# set build output directory
set(DIR_COMMON_OUTPUT
	${CMAKE_BINARY_DIR}/${CMAKE_BUILD_TYPE}/${GAMEDIR}/bin/
)
message(STATUS "Compiled binaries output directory: ${DIR_COMMON_OUTPUT}")

if(ENABLE_TRACY_PROFILER)
	add_subdirectory("${CMAKE_SOURCE_DIR}/tracy_client")
endif()

if(BUILD_CLIENT)
	add_subdirectory(client)
endif()

if(BUILD_SERVER)
	add_subdirectory(server)
endif()

if(BUILD_UTILS)
	add_subdirectory(utils)
endif()

if(BUILD_GAME_LAUNCHER)
	add_subdirectory(game_launcher)
endif()

if(BUILD_CLIENT)
	set_target_properties(client PROPERTIES DEBUG_POSTFIX "${XASH_BUILD_POSTFIX}")
	set_target_properties(client PROPERTIES RELEASE_POSTFIX "${XASH_BUILD_POSTFIX}")
	set_target_properties(client PROPERTIES RELWITHDEBINFO_POSTFIX "${XASH_BUILD_POSTFIX}")
	set_target_properties(client PROPERTIES MINSIZEREL_POSTFIX "${XASH_BUILD_POSTFIX}")

	set_target_properties(client PROPERTIES 
		ARCHIVE_OUTPUT_DIRECTORY ${DIR_COMMON_OUTPUT}
		LIBRARY_OUTPUT_DIRECTORY ${DIR_COMMON_OUTPUT}
		RUNTIME_OUTPUT_DIRECTORY ${DIR_COMMON_OUTPUT}
	)
endif()

if(BUILD_SERVER)
	set_target_properties(server PROPERTIES DEBUG_POSTFIX "${XASH_BUILD_POSTFIX}")
	set_target_properties(server PROPERTIES RELEASE_POSTFIX "${XASH_BUILD_POSTFIX}")
	set_target_properties(server PROPERTIES RELWITHDEBINFO_POSTFIX "${XASH_BUILD_POSTFIX}")
	set_target_properties(server PROPERTIES MINSIZEREL_POSTFIX "${XASH_BUILD_POSTFIX}")

	set_target_properties(server PROPERTIES 
		ARCHIVE_OUTPUT_DIRECTORY ${DIR_COMMON_OUTPUT}
		LIBRARY_OUTPUT_DIRECTORY ${DIR_COMMON_OUTPUT}
		RUNTIME_OUTPUT_DIRECTORY ${DIR_COMMON_OUTPUT}
	)
endif()
