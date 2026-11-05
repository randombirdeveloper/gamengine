#ifndef GAME_FPS_AUDIO_DEFS_H
#define GAME_FPS_AUDIO_DEFS_H

#include "game/fps_defs.h"

#define FPS_WAV_RIFLE "@assets://audio/sfx_rifle_shot.wav"
#define FPS_WAV_PISTOL "@assets://audio/sfx_pistol_shot.wav"
#define FPS_WAV_SMG "@assets://audio/sfx_smg_shot.wav"
#define FPS_WAV_SLASH "@assets://audio/sfx_knife_slash.wav"
#define FPS_WAV_KNIFE_HIT "@assets://audio/sfx_knife_hit.wav"
#define FPS_WAV_STEP_WALK "@assets://audio/sfx_step_walk.wav"
#define FPS_WAV_STEP_SNEAK "@assets://audio/sfx_step_sneak.wav"
#define FPS_WAV_CROUCH "@assets://audio/sfx_crouch.wav"
#define FPS_WAV_PRONE "@assets://audio/sfx_prone.wav"
#define FPS_WAV_GROWL "@assets://audio/sfx_creature_growl.wav"
#define FPS_WAV_ATTACK "@assets://audio/sfx_creature_attack.wav"
#define FPS_WAV_HURT "@assets://audio/sfx_creature_hit.wav"
#define FPS_WAV_RELOAD "@assets://audio/sfx_reload.wav"
#define FPS_WAV_EQUIP "@assets://audio/sfx_equip.wav"
#define FPS_WAV_AMBIENCE "@assets://audio/sfx_hospital_ambience.wav"
#define FPS_WAV_EXPLOSION "@assets://audio/sfx_explosion.wav"
#define FPS_WAV_FLASHBANG "@assets://audio/sfx_flashbang.wav"

#define FPS_VOL_LOUD ((float)1.0f)
#define FPS_VOL_NORMAL ((float)0.75f)
#define FPS_VOL_QUIET ((float)0.35f)
#define FPS_VOL_SUBTLE ((float)0.18f)

#define FPS_AUDIO_MANIFEST_URI "@manifests://fps_audio.manifest"
#define FPS_AUDIO_ASSET_KEYS {"fps_audio_ambience", "fps_audio_rifle", "fps_audio_pistol", "fps_audio_smg", "fps_audio_slash", "fps_audio_knife_hit", "fps_audio_step_walk", "fps_audio_step_sneak", "fps_audio_crouch", "fps_audio_prone", "fps_audio_growl", "fps_audio_attack", "fps_audio_hurt", "fps_audio_reload", "fps_audio_equip", "fps_audio_explosion", "fps_audio_flashbang"}
#define FPS_AUDIO_GAIN_KEYS {"asset.fps_audio_ambience.gain", "asset.fps_audio_rifle.gain", "asset.fps_audio_pistol.gain", "asset.fps_audio_smg.gain", "asset.fps_audio_slash.gain", "asset.fps_audio_knife_hit.gain", "asset.fps_audio_step_walk.gain", "asset.fps_audio_step_sneak.gain", "asset.fps_audio_crouch.gain", "asset.fps_audio_prone.gain", "asset.fps_audio_growl.gain", "asset.fps_audio_attack.gain", "asset.fps_audio_hurt.gain", "asset.fps_audio_reload.gain", "asset.fps_audio_equip.gain", "asset.fps_audio_explosion.gain", "asset.fps_audio_flashbang.gain"}

#endif
