cmake_minimum_required(VERSION 3.19)

project(pxlz4)
include(CompilerRuntime)

add_executable(${PROJECT_NAME} pxlz4.cpp "../common/lz4container.cpp")
target_include_directories(${PROJECT_NAME} PRIVATE "../common" "../../common")
target_link_libraries(${PROJECT_NAME} PRIVATE pxwm_format)

if(NOT MSVC)
	target_compile_options(${PROJECT_NAME} PRIVATE -fno-exceptions -fvisibility=hidden)
endif()

if(ENABLE_STATIC_CRT_LINKING)
	set_compiler_runtime(${PROJECT_NAME} STATIC)
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
	POSITION_INDEPENDENT_CODE 1)

if(MSVC)
	install(FILES $<TARGET_PDB_FILE:${PROJECT_NAME}> DESTINATION "${GAMEDIR}/${UTILS_INSTALL_DIR}/")
endif()

install(TARGETS ${PROJECT_NAME}
	DESTINATION "${GAMEDIR}/${UTILS_INSTALL_DIR}/"
	PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE
	    GROUP_READ GROUP_EXECUTE
		WORLD_READ WORLD_EXECUTE)
