# Thermal Optics and Room Switches

Thermal vision renders actual scene meshes through depth-tested static and skinned pipelines. Both pipelines share `fps_thermal.frag.glsl`; existing vertex shaders carry material heat, palette index and equip blend through the tint varying. Living monsters use the configured live heat, dead monsters use residual heat, and architecture, props and training targets use cold heat. These normalized values model visual signatures rather than measured physical temperatures.

The fragment shader preserves texture and surface-normal detail while mapping heat to White Hot, Black Hot, Green Hot, Red Hot or Iron palettes. Scene depth occludes targets. Graffiti and muzzle-effect overlays are omitted while optics are active. Stowing restores the regular pipelines; weapon rendering remains suppressed while looking through optics.

`fps_gpu_material` owns mesh submission and material encoding. Both thermal pipelines participate in the existing GPU view initialization rollback and destruction lifecycle. The frame loop introduces no heap allocations.

The HUD draws four lens masks, a crosshair, localized palette text, zoom and battery. Enemy health bars no longer generate heat rectangles. Q equips optics, N cycles palettes and X cycles magnification through the rebindable actions.

`fps_renderer.cfg` contains the required `fps.thermal.heat` tuple ordered as cold, live and dead heat. Loading rejects nonfinite values, values outside the normalized range and configurations that violate cold < dead < live.

Room switches use real wall segments for placement, an outer case and an illuminated green/red rocker. `fps_interaction_actions` combines switch focus with other interactions, rejects obstructed switches and executes a single toggle on the interaction key edge. The existing localized action tooltip and input binding prompt remain authoritative.

Surface query local bounds use `aabb3_half_extents`, ensuring that transforming local geometry reproduces the rendered wall bounds. Previously doubled local extents could block switch focus before a ray reached the visible wall.

Snapshot variants 17-21 capture the five palettes with a visible zombie; 22-23 capture a close view of the switch with lights on/off. These snapshot changes do not mutate live gameplay state. PNG previews are in `docs/screenshots/hospital-white-hot.png`, `hospital-black-hot.png`, `hospital-green-hot.png`, `hospital-red-hot.png`, `hospital-iron.png`, `hospital-switch-on.png` and `hospital-switch-off.png`.

Headless verification covers palette cycling, thermal material encoding, thermal frame recording and stow restoration, heat configuration validation, renderer rollback/OOM cleanup, wall local/world bound agreement, switch visibility, edge-triggered toggles and occlusion.
