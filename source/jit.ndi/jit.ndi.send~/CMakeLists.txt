include(../../max-sdk-base/script/max-pretarget.cmake)

include_directories(
		"${MAX_SDK_INCLUDES}"
		"${MAX_SDK_MSP_INCLUDES}"
		"${MAX_SDK_JIT_INCLUDES}"
		"${JIT_NDI_COMMON_INCLUDES}"
)

set(PROJECT_SRC
		"jit.ndi.send.c"
		"jit.ndi.send.gl.c"
		"max.jit.ndi.send~.c"
		"${MAX_SDK_INCLUDES}/common/commonsyms.c"
)

add_library(
		${PROJECT_NAME}
		MODULE
		${PROJECT_SRC}
)

target_link_libraries(
		${PROJECT_NAME}
		PRIVATE
		newtek-ndi-sdk
		yxml
)

if (APPLE)
	target_link_libraries(${PROJECT_NAME} PRIVATE "-framework OpenGL")
elseif (WIN32)
	target_link_libraries(${PROJECT_NAME} PRIVATE opengl32)
endif ()

include(../../max-sdk-base/script/max-posttarget.cmake)