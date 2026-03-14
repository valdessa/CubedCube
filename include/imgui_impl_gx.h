// imgui_impl_gx.h
// ImGui Backend for Nintendo GameCube GX (fixed-function pipeline)
// Based on imgui_impl_opengl2

#pragma once
#include "imgui.h"

#ifdef IMGUI_ENABLED

IMGUI_IMPL_API bool     ImGui_ImplGX_Init();
IMGUI_IMPL_API void     ImGui_ImplGX_Shutdown();
IMGUI_IMPL_API void     ImGui_ImplGX_NewFrame();
IMGUI_IMPL_API void     ImGui_ImplGX_RenderDrawData(ImDrawData* draw_data);
IMGUI_IMPL_API void     ImGui_ImplGX_UpdateTexture(ImTextureData* tex);

#endif // IMGUI_ENABLED
