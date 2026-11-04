# FPS Q02 Config Bootstrap Validation

Date: 4 November 2026. Base commit: `c07aacd` with the recorded Q02 working tree.

Required UI theme data now rejects missing, mistyped and out-of-range fields. An absent optional user preference file uses defaults; malformed syntax, unsupported version, invalid locale, invalid scale, OOM and write failure remain typed errors. GPU bootstrap propagates these failures and retains reverse-order cleanup.

Magazine physics, hand phase timing and gurney transition timing now load from `@config://fps_interactions.cfg` into one immutable `FpsInteractionTuning`. Module bootstrap injects hand/gurney values into `FpsGame`; GPU bootstrap injects magazine values into its presentation pool. Restart, cancel and pool clear preserve the validated settings.

Config SHA256: `CFDF49458CB3EBC60364112E57488F5DE8DA9039F39A49EA2826C290D49B8936`.

Debug executable SHA256: `D00517810995A02DD04904B27FF30B84E810A8313E1EA270B6EFA3232C3DADC5`.

Focused evidence:

- `game.fps_interaction_tuning`: 4 cases, 154 assertions, including missing/range/OOM rollback.
- `game.fps_gurney_profile`: injected transition timing.
- `fps_hand_interaction`, `fps_gurney_interaction`, `game.fps_magazine_props`: existing behavior retained.
- `fps_game_module_bootstrap`: production config values survive restart in owned gameplay state.
- Full Debug CTest: passed.
