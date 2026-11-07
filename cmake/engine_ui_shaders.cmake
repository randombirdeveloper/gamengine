find_program(ENGINE_GLSLANG_EXECUTABLE NAMES glslang glslangValidator
    HINTS "${CMAKE_SOURCE_DIR}/build/tools/glslang/bin")
if(ENGINE_GLSLANG_EXECUTABLE)
    set(UI_SHADER_OUTPUTS "")
    foreach(SHADER ui_batch decal mesh_forward_pbr shadow_depth skybox sprite_batch)
      foreach(STAGE vert frag)
        set(UI_SHADER_SOURCE "${CMAKE_SOURCE_DIR}/data/shaders/${SHADER}.${STAGE}.glsl")
        set(UI_SHADER_OUTPUT "${CMAKE_SOURCE_DIR}/data/shaders/spirv/${SHADER}.${STAGE}.spv")
        add_custom_command(OUTPUT "${UI_SHADER_OUTPUT}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_SOURCE_DIR}/data/shaders/spirv"
            COMMAND "${ENGINE_GLSLANG_EXECUTABLE}" -V -S ${STAGE} "${UI_SHADER_SOURCE}" -o "${UI_SHADER_OUTPUT}"
            DEPENDS "${UI_SHADER_SOURCE}" VERBATIM)
        list(APPEND UI_SHADER_OUTPUTS "${UI_SHADER_OUTPUT}")
      endforeach()
    endforeach()
    add_custom_target(engine_ui_shaders ALL DEPENDS ${UI_SHADER_OUTPUTS})
    add_custom_target(shader_verify DEPENDS engine_ui_shaders)
    add_dependencies(engine_app engine_ui_shaders)
else()
    add_custom_target(shader_verify)
endif()
