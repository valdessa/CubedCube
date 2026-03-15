//-----------------------------------------------------------------------------
// DEAR IMGUI COMPILE-TIME OPTIONS
// Nintendo GameCube configuration
//-----------------------------------------------------------------------------

#pragma once

// GameCube has no filesystem access, clipboard, shell, or IME support
#define IMGUI_DISABLE_FILE_FUNCTIONS
#define IMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS

// Disable SSE (GameCube is PowerPC)
#define IMGUI_DISABLE_SSE
