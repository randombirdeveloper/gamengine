#ifndef EDITOR_EDITOR_ATTRIBUTE_EDITOR_DEFS_H
#define EDITOR_EDITOR_ATTRIBUTE_EDITOR_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define ATTR_MAX_PARAMS ((size_t)4U)
#define ATTR_MAX_SECTIONS ((size_t)4U)
#define ATTR_NAME_MAX_LEN ((size_t)32U)
#define ATTR_KEY_MAX_LEN ((size_t)24U)

#define ATTR_ZERO_SZ ((size_t)0U)
#define ATTR_ONE_SZ ((size_t)1U)

#define ATTR_SECTION_TRANSFORM ((size_t)0U)
#define ATTR_SECTION_RENDERER ((size_t)1U)
#define ATTR_SECTION_SCRIPT ((size_t)2U)
#define ATTR_SECTION_PHYSICS ((size_t)3U)

#define ATTR_SEC_NAME_TRANSFORM "Transform3D"
#define ATTR_SEC_NAME_RENDERER "Renderer"
#define ATTR_SEC_NAME_SCRIPT "Script Component"
#define ATTR_SEC_NAME_PHYSICS "Physics Collider"

#define ATTR_KEY_MOVE_SPEED "move_speed"
#define ATTR_KEY_JUMP_FORCE "jump_force"
#define ATTR_KEY_STAMINA "stamina_cost"
#define ATTR_KEY_SCALE "scale_factor"

#define ATTR_DEF_MOVE_SPEED (180.0f)
#define ATTR_DEF_JUMP_FORCE (350.0f)
#define ATTR_DEF_STAMINA (15.0f)
#define ATTR_DEF_SCALE (1.0f)

typedef struct ScriptAttributeParam {
    char key[ATTR_KEY_MAX_LEN];
    float value;
    bool is_active;
} ScriptAttributeParam;

#endif
