#ifndef GAME_FPS_UI_PALETTE_DEFS_H
#define GAME_FPS_UI_PALETTE_DEFS_H
#include "math/vec4.h"
#define FPS_PALETTE_BACKGROUND ((Vec4){0.035F, 0.055F, 0.078F, 0.980F})
#define FPS_PALETTE_SURFACE ((Vec4){0.055F, 0.085F, 0.115F, 0.960F})
#define FPS_PALETTE_RAISED ((Vec4){0.090F, 0.140F, 0.180F, 0.980F})
#define FPS_PALETTE_BORDER ((Vec4){0.220F, 0.300F, 0.350F, 0.800F})
#define FPS_PALETTE_TEXT ((Vec4){0.940F, 0.940F, 0.900F, 1.000F})
#define FPS_PALETTE_MUTED ((Vec4){0.570F, 0.650F, 0.690F, 1.000F})
#define FPS_PALETTE_ACCENT ((Vec4){1.000F, 0.270F, 0.330F, 1.000F})
#define FPS_PALETTE_TEAL ((Vec4){0.360F, 0.910F, 0.780F, 1.000F})
#define FPS_PALETTE_DANGER ((Vec4){1.000F, 0.180F, 0.250F, 1.000F})
#define FPS_PALETTE_ARMOR ((Vec4){0.320F, 0.670F, 0.950F, 1.000F})
#define FPS_PALETTE_KEYS {"fps.ui.palette.background", "fps.ui.palette.surface", "fps.ui.palette.raised", "fps.ui.palette.border", "fps.ui.palette.text", "fps.ui.palette.muted", "fps.ui.palette.accent", "fps.ui.palette.teal", "fps.ui.palette.danger", "fps.ui.palette.armor"}
#define FPS_PALETTE_DEFAULTS {FPS_PALETTE_BACKGROUND, FPS_PALETTE_SURFACE, FPS_PALETTE_RAISED, FPS_PALETTE_BORDER, FPS_PALETTE_TEXT, FPS_PALETTE_MUTED, FPS_PALETTE_ACCENT, FPS_PALETTE_TEAL, FPS_PALETTE_DANGER, FPS_PALETTE_ARMOR}
#define FPS_PALETTE_ALPHA_INDEX 3U
#define FPS_PALETTE_CHANNEL_COUNT 4U
#define FPS_PALETTE_CHANNEL_MAX (1.0)
#endif
