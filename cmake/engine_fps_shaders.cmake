find_program(ENGINE_GLSLANG_EXECUTABLE NAMES glslang glslangValidator
    HINTS "${CMAKE_SOURCE_DIR}/build/tools/glslang/bin")
if(ENGINE_GLSLANG_EXECUTABLE)
    set(FPS_SHADER_OUTPUTS "")
    foreach(SHADER fps_mesh fps_decal fps_hud fps_skinned ui_batch)
      foreach(STAGE vert frag)
        set(FPS_SHADER_SOURCE "${CMAKE_SOURCE_DIR}/data/shaders/${SHADER}.${STAGE}.glsl")
        set(FPS_SHADER_OUTPUT "${CMAKE_SOURCE_DIR}/data/shaders/spirv/${SHADER}.${STAGE}.spv")
        add_custom_command(OUTPUT "${FPS_SHADER_OUTPUT}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_SOURCE_DIR}/data/shaders/spirv"
            COMMAND "${ENGINE_GLSLANG_EXECUTABLE}" -V -S ${STAGE} "${FPS_SHADER_SOURCE}" -o "${FPS_SHADER_OUTPUT}"
            DEPENDS "${FPS_SHADER_SOURCE}" VERBATIM)
        list(APPEND FPS_SHADER_OUTPUTS "${FPS_SHADER_OUTPUT}")
      endforeach()
    endforeach()
    add_custom_target(engine_fps_shaders ALL DEPENDS ${FPS_SHADER_OUTPUTS})
    add_dependencies(engine_app engine_fps_shaders)
endif()
