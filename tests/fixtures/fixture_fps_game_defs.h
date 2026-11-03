#ifndef TESTS_FIXTURES_FIXTURE_FPS_GAME_DEFS_H
#define TESTS_FIXTURES_FIXTURE_FPS_GAME_DEFS_H

#define FIXTURE_FPS_WEAPON_CONFIG "[fps.ak47]\nstats = (38.0, 38.0, 30.0, 120.0)\ntiming = (0.105, 1.85, 1.0, 1000.0)\nrecoil = (0.65, 0.22, 6.5, 12.0)\nspread = (0.08, 0.13, 3.5, 2.5)\nmuzzle = (0.0, 0.03, 0.50)\n\n[fps.p90]\nstats = (22.0, 22.0, 50.0, 120.0)\ntiming = (0.068, 1.65, 1.0, 800.0)\nrecoil = (0.38, 0.30, 8.0, 9.0)\nspread = (0.12, 0.10, 3.0, 3.0)\nmuzzle = (0.0, 0.02, 0.40)\n\n[fps.glock]\nstats = (28.0, 28.0, 17.0, 120.0)\ntiming = (0.18, 1.20, 1.0, 700.0)\nrecoil = (0.45, 0.10, 9.0, 7.0)\nspread = (0.03, 0.10, 2.0, 4.0)\nmuzzle = (0.0, 0.01, 0.32)\n\n[fps.knife]\nstats = (55.0, 175.0, 1.0, 1.0)\ntiming = (0.35, 0.0, 1.0, 2.5)\nrecoil = (0.0, 0.0, 6.5, 0.0)\nspread = (0.0, 0.0, 0.0, 0.0)\nmuzzle = (0.0, 0.0, 0.25)\n\n[fps.shotgun]\nstats = (18.0, 18.0, 8.0, 32.0)\ntiming = (0.75, 2.4, 8.0, 150.0)\nrecoil = (1.35, 0.35, 4.0, 15.0)\nspread = (3.0, 0.2, 6.0, 2.0)\nmuzzle = (0.0, 0.02, 0.65)\n"
#define FIXTURE_FPS_SETTINGS { {{38U, 38U, 30U, 120U, 1U, 0.105F, 1.85F, 1000.0F, 0.65F, 0.22F, 6.5F, 12.0F, 0.08F, 0.13F, 3.5F, 2.5F, {0.0F, 0.03F, 0.5F}} , {22U, 22U, 50U, 120U, 1U, 0.068F, 1.65F, 800.0F, 0.38F, 0.3F, 8.0F, 9.0F, 0.12F, 0.1F, 3.0F, 3.0F, {0.0F, 0.02F, 0.4F}} , {28U, 28U, 17U, 120U, 1U, 0.18F, 1.2F, 700.0F, 0.45F, 0.1F, 9.0F, 7.0F, 0.03F, 0.1F, 2.0F, 4.0F, {0.0F, 0.01F, 0.32F}} , {55U, 175U, 1U, 1U, 1U, 0.35F, 0.0F, 2.5F, 0.0F, 0.0F, 6.5F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F, {0.0F, 0.0F, 0.25F}} , {18U, 18U, 8U, 32U, 8U, 0.75F, 2.4F, 150.0F, 1.35F, 0.35F, 4.0F, 15.0F, 3.0F, 0.2F, 6.0F, 2.0F, {0.0F, 0.02F, 0.65F}}} }

#define FIXTURE_FPS_FEEDBACK_CONFIG {2048U, 256U, 8U}
#define FIXTURE_FPS_EFFECT_CONFIG "[fps.feedback]\ncapacity = 2048\nper_tick = 256\nbuffered_ticks = 8\n"

#endif
