#ifndef SCENE_SCENE_JSON_LOADER_DEFS_H
#define SCENE_SCENE_JSON_LOADER_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define SCENE_JSON_ZERO_SZ               ((size_t)0U)
#define SCENE_JSON_STEP_SZ               ((size_t)1U)
#define SCENE_JSON_ONE_SZ                ((size_t)1U)
#define SCENE_JSON_NULL_LEN              ((size_t)4U)
#define SCENE_JSON_HEX_COLOR_LEN         ((size_t)7U)

#define SCENE_JSON_U32_ZERO              0U
#define SCENE_JSON_U32_ONE               1U
#define SCENE_JSON_U32_TWO               2U
#define SCENE_JSON_U32_THREE             3U
#define SCENE_JSON_U32_FOUR              4U
#define SCENE_JSON_U32_FIVE              5U
#define SCENE_JSON_U32_SIX               6U
#define SCENE_JSON_HEX_BASE              16U
#define SCENE_JSON_HEX_OFFSET            10U

#define SCENE_JSON_ZERO_F32              0.0f
#define SCENE_JSON_ONE_F32               1.0f
#define SCENE_JSON_HALF_FACTOR           0.5f
#define SCENE_JSON_BYTE_TO_F32           255.0f
#define SCENE_JSON_DECIMAL_BASE          10.0f
#define SCENE_JSON_DEFAULT_SPRITE_DIM    32.0f

#define SCENE_JSON_CHAR_QUOTE            '"'
#define SCENE_JSON_CHAR_COLON            ':'
#define SCENE_JSON_CHAR_COMMA            ','
#define SCENE_JSON_CHAR_SPACE            ' '
#define SCENE_JSON_CHAR_HASH             '#'
#define SCENE_JSON_CHAR_BRACE_OPEN       '{'
#define SCENE_JSON_CHAR_BRACE_CLOSE      '}'
#define SCENE_JSON_CHAR_BRACKET_OPEN     '['
#define SCENE_JSON_CHAR_BRACKET_CLOSE    ']'
#define SCENE_JSON_CHAR_MINUS            '-'
#define SCENE_JSON_CHAR_DOT              '.'
#define SCENE_JSON_CHAR_ZERO             '0'
#define SCENE_JSON_CHAR_NINE             '9'
#define SCENE_JSON_CHAR_HEX_A_UPPER      'A'
#define SCENE_JSON_CHAR_HEX_F_UPPER      'F'
#define SCENE_JSON_CHAR_HEX_A_LOWER      'a'
#define SCENE_JSON_CHAR_HEX_F_LOWER      'f'

#define SCENE_JSON_KEY_POS_X             "PosX"
#define SCENE_JSON_KEY_POS_Y             "PosY"
#define SCENE_JSON_KEY_POS_Z             "PosZ"
#define SCENE_JSON_KEY_ROT_X             "RotX"
#define SCENE_JSON_KEY_ROT_Y             "RotY"
#define SCENE_JSON_KEY_ROT_Z             "RotZ"
#define SCENE_JSON_KEY_SCALE_X           "ScaleX"
#define SCENE_JSON_KEY_SCALE_Y           "ScaleY"
#define SCENE_JSON_KEY_SCALE_Z           "ScaleZ"
#define SCENE_JSON_KEY_COL_W             "ColliderW"
#define SCENE_JSON_KEY_COL_H             "ColliderH"
#define SCENE_JSON_KEY_COL_SHAPE         "ColliderShape"
#define SCENE_JSON_KEY_IS_TRIGGER        "IsTrigger"
#define SCENE_JSON_KEY_RB_TYPE           "RigidbodyType"
#define SCENE_JSON_KEY_MASS              "Mass"
#define SCENE_JSON_KEY_GRAV_SCALE        "GravityScale"
#define SCENE_JSON_KEY_CAM_PROJ          "CameraProj"
#define SCENE_JSON_KEY_CAM_FOV           "CameraFov"
#define SCENE_JSON_KEY_SPRITE_COLOR      "SpriteColor"
#define SCENE_JSON_KEY_ALBEDO_HEX        "Mat2DAlbedo"
#define SCENE_JSON_KEY_MESH_TINT_HEX     "MaterialColor"
#define SCENE_JSON_KEY_TEX_PATH          "TexturePath"
#define SCENE_JSON_KEY_TAG               "Tag"
#define SCENE_JSON_KEY_NAME              "Name"
#define SCENE_JSON_KEY_GAME_MODULE       "GameModule"
#define SCENE_JSON_KEY_ENTITIES_UPPER    "Entities"
#define SCENE_JSON_KEY_ENTITIES_LOWER    "entities"
#define SCENE_JSON_KEY_CHILDREN          "Children"

#define SCENE_JSON_KEY_SCHEMA_VER        "SchemaVersion"
#define SCENE_JSON_KEY_SCENE_ID          "SceneId"
#define SCENE_JSON_KEY_ENTITY_ID         "EntityId"
#define SCENE_JSON_KEY_PARENT_ID         "ParentId"
#define SCENE_JSON_KEY_COMPONENTS        "Components"
#define SCENE_JSON_KEY_TYPE              "Type"
#define SCENE_JSON_KEY_DATA              "Data"
#define SCENE_JSON_MAX_CANONICAL_ENTITIES 256U

#define SCENE_JSON_VAL_DYNAMIC           "Dynamic"
#define SCENE_JSON_VAL_KINEMATIC         "Kinematic"
#define SCENE_JSON_VAL_CIRCLE            "Circle"
#define SCENE_JSON_VAL_TRUE              "true"
#define SCENE_JSON_VAL_PERSPECTIVE       "Perspective"
#define SCENE_JSON_VAL_PLAYER            "Player"
#define SCENE_JSON_VAL_HERO              "Hero"
#define SCENE_JSON_VAL_ENEMY             "Enemy"
#define SCENE_JSON_STR_NULL              "null"

#define SCENE_JSON_COMP_RB2D             "RigidBody2DComponent"
#define SCENE_JSON_COMP_COL2D            "Collider2DComponent"
#define SCENE_JSON_COMP_CAMERA           "CameraComponent"

#endif
