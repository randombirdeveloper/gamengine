#ifndef EDITOR_EDITOR_BUILD_DEFS_H
#define EDITOR_EDITOR_BUILD_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define BUILD_NAME_MAX_LEN ((size_t)32U)
#define BUILD_PATH_MAX_LEN ((size_t)64U)
#define BUILD_MSG_MAX_LEN ((size_t)64U)
#define BUILD_MAX_LOGS ((size_t)6U)

#define BUILD_ZERO_SZ ((size_t)0U)
#define BUILD_ONE_SZ ((size_t)1U)

#define BUILD_INT_ZERO ((int32_t)0)
#define BUILD_INT_ONE ((int32_t)1)
#define BUILD_INT_TWO ((int32_t)2)
#define BUILD_INT_FOUR ((int32_t)4)
#define BUILD_INT_SIX ((int32_t)6)
#define BUILD_INT_EIGHT ((int32_t)8)
#define BUILD_INT_TEN ((int32_t)10)
#define BUILD_INT_SIXTEEN ((int32_t)16)
#define BUILD_INT_TWENTY ((int32_t)20)

#define BUILD_F32_ZERO (0.0f)
#define BUILD_F32_HALF (0.5f)
#define BUILD_FONT_SCALE ((uint32_t)1U)
#define BUILD_CHAR_NULL ((char)'\0')

#define BUILD_DIALOG_WIDTH ((int32_t)420)
#define BUILD_DIALOG_HEIGHT ((int32_t)250)
#define BUILD_DIALOG_PAD_X ((int32_t)16)
#define BUILD_DIALOG_PAD_Y ((int32_t)14)
#define BUILD_BAR_HEIGHT ((int32_t)16)
#define BUILD_BTN_WIDTH ((int32_t)100)
#define BUILD_BTN_HEIGHT ((int32_t)24)

#define BUILD_PERCENT_CONFIG ((uint32_t)20U)
#define BUILD_PERCENT_PACKAGE ((uint32_t)50U)
#define BUILD_PERCENT_COMPILE ((uint32_t)80U)
#define BUILD_PERCENT_DONE ((uint32_t)100U)

#define BUILD_COLOR_BACKDROP ((uint32_t)0x80000000U)
#define BUILD_COLOR_BG ((uint32_t)0x252526U)
#define BUILD_COLOR_BORDER ((uint32_t)0x007ACDU)
#define BUILD_COLOR_HEADER_BG ((uint32_t)0x2D2D30U)
#define BUILD_COLOR_TEXT_TITLE ((uint32_t)0xFFFFFFU)
#define BUILD_COLOR_TEXT_BODY ((uint32_t)0xCCCCCCU)
#define BUILD_COLOR_TEXT_DIM ((uint32_t)0x808080U)
#define BUILD_COLOR_TEXT_SUCCESS ((uint32_t)0x2ECC71U)
#define BUILD_COLOR_BAR_BG ((uint32_t)0x1E1E1EU)
#define BUILD_COLOR_BAR_FILL ((uint32_t)0x007ACDU)
#define BUILD_COLOR_BTN_BG ((uint32_t)0x333333U)
#define BUILD_COLOR_BTN_BORDER ((uint32_t)0x555555U)
#define BUILD_COLOR_BTN_PRIMARY ((uint32_t)0x0E639CU)

#define BUILD_DEFAULT_NAME "game_build"
#define BUILD_DEFAULT_EXE_PATH "build/bin/game_build.exe"
#define BUILD_DEFAULT_SCENE "main.scene"
#define BUILD_DEFAULT_PLATFORM "Windows x64 Standalone"

#define BUILD_TITLE_DIALOG "Game Executable Builder (x64)"
#define BUILD_LABEL_TARGET "Target: "
#define BUILD_LABEL_PLATFORM "Platform: "
#define BUILD_LABEL_STATUS "Status: "
#define BUILD_LABEL_READY "Ready to compile game executable."
#define BUILD_LABEL_CONFIG "Configuring manifest & build graph..."
#define BUILD_LABEL_PACKAGE "Packaging scene assets into bundle..."
#define BUILD_LABEL_COMPILE "Compiling standalone game runtime..."
#define BUILD_LABEL_SUCCESS "Game Executable Built Successfully!"
#define BUILD_LABEL_FAILED "Build failed. Check console logs."

#define BUILD_LOG_1 "[BUILD] Initializing standalone build pipeline..."
#define BUILD_LOG_2 "[BUILD] Assembling scenes, textures, and scripts..."
#define BUILD_LOG_3 "[BUILD] Invoking ISO C17 compiler & linker..."
#define BUILD_LOG_4 "[BUILD] Output generated: build/bin/game_build.exe"

#define BUILD_BTN_BUILD_LABEL "Build Now"
#define BUILD_BTN_CANCEL_LABEL "Cancel"
#define BUILD_BTN_RUN_LABEL "Run Game"

typedef enum EditorBuildState {
    BUILD_STATE_IDLE = 0,
    BUILD_STATE_CONFIGURING = 1,
    BUILD_STATE_PACKAGING = 2,
    BUILD_STATE_COMPILING = 3,
    BUILD_STATE_SUCCESS = 4,
    BUILD_STATE_FAILED = 5
} EditorBuildState;

#endif
