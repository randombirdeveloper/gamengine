#ifndef GAME_FPS_UI_THEME_DEFS_H
#define GAME_FPS_UI_THEME_DEFS_H

#include <stdint.h>

#define FPS_UI_CONFIG_URI "@config://fps_ui.cfg"

#define FPS_UI_KEY_FS_PRIMARY "fps.ui.tokens.font_size_primary"
#define FPS_UI_KEY_FS_TITLE "fps.ui.tokens.font_size_title"
#define FPS_UI_KEY_FS_BODY "fps.ui.tokens.font_size_body"
#define FPS_UI_KEY_FS_CAPTION "fps.ui.tokens.font_size_caption"
#define FPS_UI_KEY_LH_FACTOR "fps.ui.tokens.line_height_factor"
#define FPS_UI_KEY_TEXT_SCALE "fps.ui.tokens.text_scale"

#define FPS_UI_KEY_MARGIN_COMPACT "fps.ui.safe_area.margin_compact"
#define FPS_UI_KEY_MARGIN_HD "fps.ui.safe_area.margin_hd"
#define FPS_UI_KEY_MARGIN_FHD "fps.ui.safe_area.margin_fhd"
#define FPS_UI_KEY_MARGIN_QHD "fps.ui.safe_area.margin_qhd"
#define FPS_UI_KEY_WIDGET_PAD "fps.ui.safe_area.widget_padding"
#define FPS_UI_KEY_GAP_SPACING "fps.ui.safe_area.gap_spacing"

#define FPS_UI_KEY_COMPACT_MAX_H "fps.ui.profiles.compact_max_h"
#define FPS_UI_KEY_HD_MAX_H "fps.ui.profiles.hd_max_h"
#define FPS_UI_KEY_FHD_MAX_H "fps.ui.profiles.fhd_max_h"

#define FPS_UI_FS_MIN 8.0
#define FPS_UI_FS_MAX 64.0
#define FPS_UI_LH_MIN 1.0
#define FPS_UI_LH_MAX 2.5
#define FPS_UI_SCALE_MIN 0.5
#define FPS_UI_SCALE_MAX 2.5
#define FPS_UI_MARGIN_MIN 0.0
#define FPS_UI_MARGIN_MAX 120.0
#define FPS_UI_PAD_MIN 0.0
#define FPS_UI_PAD_MAX 64.0
#define FPS_UI_SPACING_MIN 0.0
#define FPS_UI_SPACING_MAX 64.0
#define FPS_UI_H_MIN 200.0
#define FPS_UI_H_MAX 4000.0

#define FPS_UI_PROFILE_COMPACT 0U
#define FPS_UI_PROFILE_HD 1U
#define FPS_UI_PROFILE_FHD 2U
#define FPS_UI_PROFILE_QHD 3U
#define FPS_UI_PROFILE_COUNT 4U

#define FPS_UI_DEFAULT_FS_PRIMARY 32.0f
#define FPS_UI_DEFAULT_FS_TITLE 24.0f
#define FPS_UI_DEFAULT_FS_BODY 20.0f
#define FPS_UI_DEFAULT_FS_CAPTION 16.0f
#define FPS_UI_DEFAULT_LH_FACTOR 1.3f
#define FPS_UI_DEFAULT_TEXT_SCALE 1.0f

#define FPS_UI_DEFAULT_MARGIN_COMPACT 16.0f
#define FPS_UI_DEFAULT_MARGIN_HD 24.0f
#define FPS_UI_DEFAULT_MARGIN_FHD 32.0f
#define FPS_UI_DEFAULT_MARGIN_QHD 40.0f
#define FPS_UI_DEFAULT_WIDGET_PAD 12.0f
#define FPS_UI_DEFAULT_GAP_SPACING 8.0f

#define FPS_UI_DEFAULT_COMPACT_MAX_H 480.0f
#define FPS_UI_DEFAULT_HD_MAX_H 800.0f
#define FPS_UI_DEFAULT_FHD_MAX_H 1200.0f

#define FPS_UI_PROFILE_SCALE_COMPACT 0.75f
#define FPS_UI_PROFILE_SCALE_HD 0.88f
#define FPS_UI_PROFILE_SCALE_FHD 1.0f
#define FPS_UI_PROFILE_SCALE_QHD 1.25f

#endif
