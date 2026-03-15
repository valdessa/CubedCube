// imgui_impl_gx.h
// ImGui Backend for Nintendo GameCube GX (fixed-function pipeline)
// Based on imgui_impl_opengl2

#pragma once
#include "imgui.h"

#ifdef IMGUI_ENABLED

#include <ogc/gx.h>  // needed for GXTexObj (typedef, can't forward-declare)

IMGUI_IMPL_API bool         ImGui_ImplGX_Init();
IMGUI_IMPL_API void         ImGui_ImplGX_Shutdown();
IMGUI_IMPL_API void         ImGui_ImplGX_NewFrame();
IMGUI_IMPL_API void         ImGui_ImplGX_RenderDrawData(ImDrawData* draw_data);
IMGUI_IMPL_API void         ImGui_ImplGX_UpdateTexture(ImTextureData* tex);

// Wrap an existing GXTexObj so it can be used with ImGui::Image().
// The GXTexObj must stay alive as long as the returned ImTextureID is used.
// Call ImGui_ImplGX_DestroyTexture() to free the wrapper (does NOT free the GXTexObj).
IMGUI_IMPL_API ImTextureID  ImGui_ImplGX_WrapTexture(GXTexObj* texObj, int width, int height);
IMGUI_IMPL_API void         ImGui_ImplGX_DestroyTexture(ImTextureID texID);

#endif // IMGUI_ENABLED
