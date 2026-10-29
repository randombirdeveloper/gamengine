find_program(GLSLC_EXECUTABLE NAMES glslc glslangValidator)

function(engine_add_shader_target TARGET_NAME SHADER_SOURCES)
    if(GLSLC_EXECUTABLE)
        foreach(SHADER_SRC IN LISTS SHADER_SOURCES)
            get_filename_component(SHADER_NAME ${SHADER_SRC} NAME)
            set(SPV_OUT "${CMAKE_BINARY_DIR}/shaders/spirv/${SHADER_NAME}.spv")
            add_custom_command(
                OUTPUT ${SPV_OUT}
                COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/shaders/spirv"
                COMMAND ${GLSLC_EXECUTABLE} -c ${SHADER_SRC} -o ${SPV_OUT}
                DEPENDS ${SHADER_SRC}
                VERBATIM
            )
            list(APPEND COMPILED_SHADERS ${SPV_OUT})
        endforeach()
        add_custom_target(${TARGET_NAME} ALL DEPENDS ${COMPILED_SHADERS})
    else()
        add_custom_target(${TARGET_NAME})
    endif()
endfunction()
