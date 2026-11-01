find_program(GLSLC_EXECUTABLE NAMES glslc)
find_program(GLSLANG_EXECUTABLE NAMES glslangValidator)
find_program(SPIRV_VAL_EXECUTABLE NAMES spirv-val)

if(ENGINE_REQUIRE_SHADERS AND NOT GLSLC_EXECUTABLE AND NOT GLSLANG_EXECUTABLE)
    message(FATAL_ERROR "Shader compiler (glslc or glslangValidator) is required for graphical builds.")
endif()

function(engine_add_shader_target TARGET_NAME SHADER_SOURCES)
    set(COMPILED_SHADERS "")
    if(GLSLC_EXECUTABLE)
        foreach(SHADER_SRC IN LISTS SHADER_SOURCES)
            get_filename_component(SHADER_NAME ${SHADER_SRC} NAME)
            set(SPV_OUT "${CMAKE_BINARY_DIR}/shaders/spirv/${SHADER_NAME}.spv")
            if(SPIRV_VAL_EXECUTABLE)
                add_custom_command(
                    OUTPUT ${SPV_OUT}
                    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/shaders/spirv"
                    COMMAND ${GLSLC_EXECUTABLE} -c ${SHADER_SRC} -o ${SPV_OUT}
                    COMMAND ${SPIRV_VAL_EXECUTABLE} ${SPV_OUT}
                    DEPENDS ${SHADER_SRC}
                    VERBATIM
                )
            else()
                add_custom_command(
                    OUTPUT ${SPV_OUT}
                    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/shaders/spirv"
                    COMMAND ${GLSLC_EXECUTABLE} -c ${SHADER_SRC} -o ${SPV_OUT}
                    DEPENDS ${SHADER_SRC}
                    VERBATIM
                )
            endif()
            list(APPEND COMPILED_SHADERS ${SPV_OUT})
        endforeach()
        add_custom_target(${TARGET_NAME} ALL DEPENDS ${COMPILED_SHADERS})
    elseif(GLSLANG_EXECUTABLE)
        foreach(SHADER_SRC IN LISTS SHADER_SOURCES)
            get_filename_component(SHADER_NAME ${SHADER_SRC} NAME)
            set(SPV_OUT "${CMAKE_BINARY_DIR}/shaders/spirv/${SHADER_NAME}.spv")
            if(SPIRV_VAL_EXECUTABLE)
                add_custom_command(
                    OUTPUT ${SPV_OUT}
                    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/shaders/spirv"
                    COMMAND ${GLSLANG_EXECUTABLE} -V ${SHADER_SRC} -o ${SPV_OUT}
                    COMMAND ${SPIRV_VAL_EXECUTABLE} ${SPV_OUT}
                    DEPENDS ${SHADER_SRC}
                    VERBATIM
                )
            else()
                add_custom_command(
                    OUTPUT ${SPV_OUT}
                    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/shaders/spirv"
                    COMMAND ${GLSLANG_EXECUTABLE} -V ${SHADER_SRC} -o ${SPV_OUT}
                    DEPENDS ${SHADER_SRC}
                    VERBATIM
                )
            endif()
            list(APPEND COMPILED_SHADERS ${SPV_OUT})
        endforeach()
        add_custom_target(${TARGET_NAME} ALL DEPENDS ${COMPILED_SHADERS})
    else()
        if(ENGINE_REQUIRE_SHADERS)
            message(FATAL_ERROR "Shader compiler (glslc or glslangValidator) required to build ${TARGET_NAME}.")
        else()
            add_custom_target(${TARGET_NAME})
        endif()
    endif()
endfunction()
