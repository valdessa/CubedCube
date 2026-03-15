//===============================================================================
// name: imgui_impl_gx.h
// date: 15/03/2026
// auth: Sebastián Valdés
// desc: ImGui Backend for Nintendo GameCube GX (fixed-function pipeline)
// ref:  Based on imgui_impl_opengl2
//===============================================================================

#pragma once
#include "imgui.h"

#include <ogc/gx.h>  

IMGUI_IMPL_API bool         ImGui_ImplGX_Init();
IMGUI_IMPL_API void         ImGui_ImplGX_Shutdown();
IMGUI_IMPL_API void         ImGui_ImplGX_NewFrame();
IMGUI_IMPL_API void         ImGui_ImplGX_RenderDrawData(ImDrawData* draw_data);
IMGUI_IMPL_API void         ImGui_ImplGX_UpdateTexture(ImTextureData* tex);

// Wrap an existing GXTexObj so it can be used with ImGui::Image().
// The GXTexObj must stay alive as long as the returned ImTextureID is used :3
// Call ImGui_ImplGX_DestroyTexture() to free the wrapper (does NOT free the GXTexObj) :p
IMGUI_IMPL_API ImTextureID  ImGui_ImplGX_WrapTexture(GXTexObj* texObj, int width, int height);
IMGUI_IMPL_API void         ImGui_ImplGX_DestroyTexture(ImTextureID texID);
