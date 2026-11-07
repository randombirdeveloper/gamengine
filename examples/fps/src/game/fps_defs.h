#ifndef GAME_FPS_DEFS_H
#define GAME_FPS_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define FPS_U32_ZERO ((uint32_t)0U)
#define FPS_U32_ONE ((uint32_t)1U)
#define FPS_U32_TWO ((uint32_t)2U)
#define FPS_U32_THREE ((uint32_t)3U)
#define FPS_U32_FOUR ((uint32_t)4U)
#define FPS_U32_FIVE ((uint32_t)5U)
#define FPS_U32_SIX ((uint32_t)6U)
#define FPS_U32_SEVEN ((uint32_t)7U)

#define FPS_SZ_ZERO ((size_t)0U)
#define FPS_SZ_ONE ((size_t)1U)

#define FPS_I32_ZERO ((int32_t)0)
#define FPS_TARGET_INDEX_NONE ((int32_t)-1)

#define FPS_F32_ZERO ((float)0.0f)
#define FPS_F32_HALF ((float)0.5f)
#define FPS_F32_ONE ((float)1.0f)
#define FPS_F32_TWO ((float)2.0f)

#define FPS_STANCE_STAND ((uint32_t)0U)
#define FPS_STANCE_CROUCH ((uint32_t)1U)
#define FPS_STANCE_PRONE ((uint32_t)2U)
#define FPS_STANCE_SNEAK ((uint32_t)3U)
#define FPS_STANCE_COUNT ((uint32_t)4U)

#define FPS_SPEED_STAND ((float)7.5f)
#define FPS_SPEED_SPRINT ((float)11.0f)
#define FPS_SPEED_CROUCH ((float)4.2f)
#define FPS_SPEED_PRONE ((float)2.2f)
#define FPS_SPEED_SNEAK ((float)3.4f)

#define FPS_HEIGHT_STAND ((float)1.65f)
#define FPS_HEIGHT_CROUCH ((float)0.95f)
#define FPS_HEIGHT_PRONE ((float)0.35f)
#define FPS_HEIGHT_LERP_SPEED ((float)10.0f)

#define FPS_NOISE_SPRINT ((float)24.0f)
#define FPS_NOISE_STAND ((float)14.0f)
#define FPS_NOISE_CROUCH ((float)6.0f)
#define FPS_NOISE_SNEAK ((float)1.5f)
#define FPS_NOISE_PRONE ((float)0.8f)
#define FPS_NOISE_GUNFIRE ((float)65.0f)
#define FPS_NOISE_KNIFE ((float)2.0f)

#define FPS_STEP_INTERVAL_SPRINT ((float)0.28f)
#define FPS_STEP_INTERVAL_WALK ((float)0.42f)
#define FPS_STEP_INTERVAL_SNEAK ((float)0.65f)

#define FPS_CAMERA_FIRST_PERSON ((uint32_t)0U)
#define FPS_CAMERA_THIRD_PERSON ((uint32_t)1U)

#define FPS_TPS_DIST_DEFAULT ((float)2.85f)
#define FPS_TPS_HEIGHT_OFFSET ((float)0.45f)
#define FPS_TPS_SHOULDER_OFFSET ((float)0.55f)

#define FPS_WEAPON_AK47 ((uint32_t)0U)
#define FPS_WEAPON_P90 ((uint32_t)1U)
#define FPS_WEAPON_GLOCK ((uint32_t)2U)
#define FPS_WEAPON_KNIFE ((uint32_t)3U)
#define FPS_WEAPON_SHOTGUN ((uint32_t)4U)
#define FPS_WEAPON_SNIPER ((uint32_t)5U)
#define FPS_WEAPON_COUNT ((uint32_t)6U)

#define FPS_AK47_DAMAGE ((uint32_t)38U)
#define FPS_AK47_FIRE_RATE ((float)0.105f)
#define FPS_AK47_MAG_CAP ((uint32_t)30U)
#define FPS_AK47_RELOAD_TIME ((float)1.85f)
#define FPS_AK47_RECOIL ((float)0.65f)

#define FPS_P90_DAMAGE ((uint32_t)22U)
#define FPS_P90_FIRE_RATE ((float)0.068f)
#define FPS_P90_MAG_CAP ((uint32_t)50U)
#define FPS_P90_RELOAD_TIME ((float)1.65f)
#define FPS_P90_RECOIL ((float)0.38f)

#define FPS_GLOCK_DAMAGE ((uint32_t)28U)
#define FPS_GLOCK_FIRE_RATE ((float)0.18f)
#define FPS_GLOCK_MAG_CAP ((uint32_t)17U)
#define FPS_GLOCK_RELOAD_TIME ((float)1.20f)
#define FPS_GLOCK_RECOIL ((float)0.45f)

#define FPS_KNIFE_SLASH_DAMAGE ((uint32_t)55U)
#define FPS_KNIFE_BACKSTAB_DAMAGE ((uint32_t)175U)
#define FPS_KNIFE_FIRE_RATE ((float)0.35f)
#define FPS_KNIFE_RANGE ((float)2.5f)
#define FPS_KNIFE_BACKSTAB_ANGLE ((float)0.55f)

#define FPS_SHOTGUN_PELLET_COUNT ((uint32_t)8U)
#define FPS_SHOTGUN_PELLET_DAMAGE ((uint32_t)28U)
#define FPS_SHOTGUN_RANGE ((float)20.0f)
#define FPS_SHOTGUN_FIRE_RATE ((float)0.75f)
#define FPS_SHOTGUN_MAG_CAP ((uint32_t)8U)
#define FPS_SHOTGUN_RELOAD_TIME ((float)2.4f)
#define FPS_SHOTGUN_RECOIL ((float)1.80f)

#define FPS_SNIPER_DAMAGE ((uint32_t)220U)
#define FPS_SNIPER_FIRE_RATE ((float)1.35f)
#define FPS_SNIPER_MAG_CAP ((uint32_t)5U)
#define FPS_SNIPER_RELOAD_TIME ((float)2.9f)
#define FPS_SNIPER_RECOIL ((float)5.2f)

#define FPS_EQUIP_HELMET ((uint32_t)0U)
#define FPS_EQUIP_JACKET ((uint32_t)1U)
#define FPS_EQUIP_JEANS ((uint32_t)2U)
#define FPS_EQUIP_BOOTS ((uint32_t)3U)
#define FPS_EQUIP_GLOVES ((uint32_t)4U)
#define FPS_EQUIP_BACKPACK ((uint32_t)5U)
#define FPS_EQUIP_SLOT_COUNT ((uint32_t)6U)

#define FPS_HELMET_DEFENSE ((uint32_t)35U)
#define FPS_JACKET_DEFENSE ((uint32_t)50U)
#define FPS_JEANS_DEFENSE ((uint32_t)15U)
#define FPS_BOOTS_DEFENSE ((uint32_t)10U)
#define FPS_GLOVES_DEFENSE ((uint32_t)5U)
#define FPS_BACKPACK_AMMO_BONUS ((uint32_t)120U)

#define FPS_MONSTER_ZOMBIE ((uint32_t)0U)
#define FPS_MONSTER_CRAWLER ((uint32_t)1U)
#define FPS_MONSTER_TANK ((uint32_t)2U)
#define FPS_MONSTER_GOLEM ((uint32_t)3U)
#define FPS_MONSTER_MUTANT ((uint32_t)4U)
#define FPS_MONSTER_BRUTE ((uint32_t)5U)
#define FPS_MONSTER_KIND_COUNT ((uint32_t)6U)

#define FPS_MONSTER_MAX_COUNT ((uint32_t)48U)

#define FPS_AI_STATE_IDLE ((uint32_t)0U)
#define FPS_AI_STATE_PATROL ((uint32_t)1U)
#define FPS_AI_STATE_ALERT ((uint32_t)2U)
#define FPS_AI_STATE_CHASE ((uint32_t)3U)
#define FPS_AI_STATE_ATTACK ((uint32_t)4U)
#define FPS_AI_STATE_HURT ((uint32_t)5U)
#define FPS_AI_STATE_DEAD ((uint32_t)6U)

#define FPS_AUDIO_EVENT_NONE ((uint32_t)0U)
#define FPS_AUDIO_EVENT_RIFLE_SHOT ((uint32_t)1U)
#define FPS_AUDIO_EVENT_PISTOL_SHOT ((uint32_t)2U)
#define FPS_AUDIO_EVENT_SMG_SHOT ((uint32_t)3U)
#define FPS_AUDIO_EVENT_KNIFE_SLASH ((uint32_t)4U)
#define FPS_AUDIO_EVENT_KNIFE_HIT ((uint32_t)5U)
#define FPS_AUDIO_EVENT_STEP_WALK ((uint32_t)6U)
#define FPS_AUDIO_EVENT_STEP_SNEAK ((uint32_t)7U)
#define FPS_AUDIO_EVENT_CROUCH ((uint32_t)8U)
#define FPS_AUDIO_EVENT_PRONE ((uint32_t)9U)
#define FPS_AUDIO_EVENT_MONSTER_GROWL ((uint32_t)10U)
#define FPS_AUDIO_EVENT_MONSTER_ATTACK ((uint32_t)11U)
#define FPS_AUDIO_EVENT_MONSTER_HIT ((uint32_t)12U)
#define FPS_AUDIO_EVENT_RELOAD ((uint32_t)13U)
#define FPS_AUDIO_EVENT_EQUIP ((uint32_t)14U)
#define FPS_AUDIO_EVENT_EXPLOSION ((uint32_t)15U)
#define FPS_AUDIO_EVENT_FLASHBANG ((uint32_t)16U)
#define FPS_AUDIO_EVENT_SNIPER_SHOT ((uint32_t)17U)
#define FPS_AUDIO_EVENT_BOLT ((uint32_t)18U)
#define FPS_AUDIO_EVENT_SCOPE_IN ((uint32_t)19U)
#define FPS_AUDIO_EVENT_SCOPE_OUT ((uint32_t)20U)
#define FPS_AUDIO_EVENT_BREATH_IN ((uint32_t)21U)
#define FPS_AUDIO_EVENT_BREATH_OUT ((uint32_t)22U)
#define FPS_AUDIO_EVENT_SMOKE_DEPLOY FPS_AUDIO_EVENT_BREATH_OUT
#define FPS_AUDIO_EVENT_COUNT ((uint32_t)23U)

#define FPS_PLAYER_INITIAL_HEALTH ((uint32_t)100U)
#define FPS_PLAYER_MAX_HEALTH ((uint32_t)100U)

#define FPS_HOSPITAL_ROOM_COUNT ((uint32_t)8U)
#define FPS_HOSPITAL_DOOR_COUNT ((uint32_t)8U)

#endif
