#ifndef GAME_FPS_RENDER_SETTINGS_DEFS_H
#define GAME_FPS_RENDER_SETTINGS_DEFS_H

#define FPS_RENDER_SETTINGS_URI "@config://fps_renderer.cfg"
#define FPS_RENDER_KEY_FOV "fps.camera.fov_degrees"
#define FPS_RENDER_KEY_NEAR "fps.camera.near_plane"
#define FPS_RENDER_KEY_FAR "fps.camera.far_plane"
#define FPS_RENDER_KEY_MOTION "fps.viewmodel.motion"
#define FPS_RENDER_KEY_THERMAL_HEAT "fps.thermal.heat"
#define FPS_RENDER_MAX_HEAT (1.0)
#define FPS_RENDER_KEY_LAMP_DIMENSIONS "fps.lighting.lamp_dimensions"
#define FPS_RENDER_KEY_LIGHT_RESPONSE "fps.lighting.response"
#define FPS_RENDER_KEY_HUD_HEIGHT "fps.hud.reference_height"
#define FPS_RENDER_MIN_HUD_HEIGHT 360.0
#define FPS_RENDER_MAX_HUD_HEIGHT 1080.0
#define FPS_RENDER_MAX_BOB 0.05
#define FPS_RENDER_MAX_RECOIL_SCALE 0.1
#define FPS_RENDER_MIN_FOV 40.0
#define FPS_RENDER_MAX_FOV 110.0
#define FPS_RENDER_MIN_NEAR 0.01
#define FPS_RENDER_MAX_NEAR 1.0
#define FPS_RENDER_MIN_FAR 10.0
#define FPS_RENDER_MAX_FAR 10000.0
#define FPS_RENDER_MAX_MODEL_SCALE 10.0
#define FPS_RENDER_MAX_OFFSET 5.0
#define FPS_RENDER_MAX_ROTATION 360.0
#define FPS_RENDER_KEY_OFFSETS {"fps.ak47.offset", "fps.p90.offset", "fps.glock.offset", "fps.knife.offset", "fps.shotgun.offset", "fps.sniper.offset"}
#define FPS_RENDER_KEY_ROTATIONS {"fps.ak47.rotation", "fps.p90.rotation", "fps.glock.rotation", "fps.knife.rotation", "fps.shotgun.rotation", "fps.sniper.rotation"}
#define FPS_RENDER_KEY_SCALES {"fps.ak47.scale", "fps.p90.scale", "fps.glock.scale", "fps.knife.scale", "fps.shotgun.scale", "fps.sniper.scale"}

#endif
