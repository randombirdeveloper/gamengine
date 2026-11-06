# FPS Combat, AI, and Presentation Polish

## 1. Overview and Scope

Phase E delivers deep gameplay polish for firearms, throwables, generic physics manipulation, AI sensory loops, procedural viewmodel rigs, and spatial audio systems.

## 2. Weapon Identity and Combat Feedback

Per-weapon configuration profiles:
- Draw and holster speeds.
- Aim-down-sights transition time.
- Movement speed multiplier.
- Hip-fire and ADS dispersion spread.
- Recoil impulse, climb, and recovery decay.
- Damage distance falloff curve.
- Reload timeline and empty magazine reload latency.
- Auditory awareness radius for AI detection.
- Muzzle flash and surface impact profiles.

Unified damage event structure:
- Attacker and target entity handles.
- Weapon type identifier.
- Damage type and struck hit zone.
- World hit position and surface normal.
- Impact direction vector and physical impulse magnitude.
- Simulation tick index.

Cross-cutting systems consuming damage events:
- Reticle hit markers with headshot indicators.
- Positional audio feedback.
- Wall and floor decal stamps.
- Target flinch animations and ragdoll impulse.

## 3. Tactical Throwables and Detonations

Hand Grenade:
- Live fuse advances while held or in flight.
- Short underhand and long overhand throw arcs.
- Self-damage calculation is strictly enforced.
- Obstacle occlusion scales explosive damage via visibility rays.
- Bounce restitution and friction load from config.

Flashbang:
- Disorientation intensity is computed from:
  1. Distance falloff factor.
  2. View-angle alignment factor.
  3. Direct line-of-sight visibility factor.
  4. Exposure duration.
  5. Recovery decay curve.
- Separate curves drive visual blindness and auditory tinnitus.
- Accessibility options tone down visual brightness without altering gameplay stun duration.

## 4. Generic Physical Object Carrying

Carrying state machine:
- `World`: Resting in physics simulation.
- `Focused`: Targeted by player look ray.
- `PickingUp`: Transitioning to player socket.
- `Carried`: Attached to carry socket.
- `Throwing`: Imparting ballistic launch velocity.

Carrying constraints:
- World collider is disabled during carry.
- Carried object cannot penetrate geometry.
- Drop positions validate via volumetric overlap test.
- Throwing re-enables collider on next simulation step.
- Concurrent carry by multiple actors is prohibited.
- Thrown objects deal kinetic impulse damage to enemies.

## 5. AI Perception and State Machine

Perception model:
- Horizontal and vertical field of view cone.
- Line of sight occlusion raycasts.
- Last seen target position memory timer.
- Environmental sound events and wall obstruction dampening.

Behavior states:
- `Idle`, `Patrol`, `Suspicious`, `Investigate`
- `Alert`, `Chase`, `Search`, `Attack`
- `Stagger`, `Retreat`, `Dead`

Optimization guidelines:
- Perception raycasts distribute across multiple frames.
- Pathfinding requests trigger only on destination change or nav revision.
- Distant AI updates at throttled tick rates.
- Enemies outside active encounters enter sleep state.

## 6. Viewmodel Animation and Procedural Rig

Authoring standards:
- Normalized coordinate space.
- Base, ADS, and sprinting offset transforms.
- Procedural two-bone IK for hand attachments.
- Sockets: muzzle, magazine well, and ejection port.

Weapon inspection trick state machine:
- `Idle` -> `Windup` -> `Spin` -> `Catch` -> `Recover`
- Firing, reloading, weapon swap, damage, or sprint interrupt immediately.
- Poses sample from static base transforms every frame to avoid drift.

## 7. Spatial Audio and Accessibility

Audio architecture:
- Material-based footstep and impact sounds.
- Acoustic reverb zones for interior and exterior spaces.
- Dynamic low-pass filtering through doors and walls.
- Multi-channel voice priority and voice limiting.

Accessibility and control options:
- Field of view and raw mouse input toggles.
- Horizontal, vertical, and ADS sensitivity curves.
- Invert Y axis, toggle or hold options for ADS, crouch, and sprint.
- Primary and secondary input rebinding with conflict alerts.
- Crosshair scaling and high-contrast color modes.
- Subtitle sizing and audio description events.
