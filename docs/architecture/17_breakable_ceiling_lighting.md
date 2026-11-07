# Breakable Ceiling Lighting

Each room has a ceiling-mounted lamp whose dimensions come from `fps.lighting.lamp_dimensions` in `fps_renderer.cfg`. `fps.lighting.response` supplies intensity, inverse-square attenuation coefficient and indirect contribution. Lamp placement follows the room center and ceiling height; the shared fixture bounds include the diffuser below its case.

`fps_ceiling_light` initializes fixture geometry, intercepts camera and muzzle hitscan rays and marks fixtures broken. Shot tracing compares fixture hits with the nearest world hit and monster; a nearer wall blocks the lamp. A constructed wall also prevents lamp damage during shot application. One accepted firearm hit breaks the lamp. Repeated hits and interaction cannot restore it.

Switching a room off immediately sets its illumination to zero. A broken lamp forces the same state regardless of subsequent switch commands. Other rooms retain their own state. Monster perception reads the same effective room state.

`fps_gpu_lighting` submits room bounds, lamp positions, enabled states and the camera position in a fragment uniform block. Static meshes, skinned monsters and decals share the same lighting calculation. The fragment shader probes toward the viewer before selecting a room, accounting for wall thickness and duplicate/shared geometry. This removes the former dependence on the room that happened to submit a surface. Light contribution uses distance attenuation and surface orientation; disabled rooms return exact zero rather than a minimum ambient term.

Intact, enabled diffuser panels are emissive. Disabled or broken panels are unlit. Geometry uses depth testing, including the ceiling lamp. Player hands and weapons inherit the player's room state. HUD elements remain usable in darkness. Thermal rendering uses its separate heat pipeline and continues to work without room lighting.

The generic `mesh_pipeline_create_configured` API declares fragment uniform-buffer counts and static, skinned or decal layouts. Existing pipeline entrypoints retain their contracts; static and skinned setup share the common implementation.

Manual saves store broken lamp bits above the existing room-enabled bits in `room_lights_mask`. Old saves have zero upper bits and remain readable. Checkpoints use the existing destroyed-obstacle list with stable lamp IDs starting at `FPS_PERSISTENT_ID_CEILING_LIGHT_BASE`; both checksum-protected save layouts remain unchanged. A new game initializes intact lamps.

Headless tests verify ceiling attachment, hitscan damage, wall occlusion, switch lockout, neighboring-room isolation, zero illumination, slot/checkpoint roundtrips, invalid arguments, resource rollback and pipeline configuration. The existing GPU allocation-failure sweeps include all lighting pipelines.

Snapshot 24 shows the enabled fixture; 25 shows the same camera after breakage. GPU previews are `docs/screenshots/hospital-ceiling-light-on.png` and `hospital-ceiling-light-broken.png`. The sampled room region is over 99.9% exact black after breakage; remaining bright pixels in that region belong to the crosshair. Measurements are recorded in `docs/validation/ceiling_light_visuals.json`.
