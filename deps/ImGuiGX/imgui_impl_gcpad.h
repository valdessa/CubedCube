//===============================================================================
// name: imgui_impl_gcpad.h
// date: 15/03/2026
// auth: Sebastián Valdés
// desc: ImGui Backend for Nintendo GameCube Controller (PAD)
//===============================================================================

#pragma once
#include "imgui.h"

IMGUI_IMPL_API bool     ImGui_ImplGCPad_Init(int screenWidth, int screenHeight);
IMGUI_IMPL_API void     ImGui_ImplGCPad_Shutdown();
IMGUI_IMPL_API void     ImGui_ImplGCPad_NewFrame(float deltaTime, bool imguiMode);

// Returns true if ImGui wants to capture the stick input (cursor mode active)
IMGUI_IMPL_API bool     ImGui_ImplGCPad_WantCapturePad();
