// imgui_impl_gcpad.h
// ImGui Backend for Nintendo GameCube Controller (PAD)

#pragma once
#include "imgui.h"

#ifdef IMGUI_ENABLED

IMGUI_IMPL_API bool     ImGui_ImplGCPad_Init();
IMGUI_IMPL_API void     ImGui_ImplGCPad_Shutdown();
IMGUI_IMPL_API void     ImGui_ImplGCPad_NewFrame(float deltaTime, bool imguiMode);

// Returns true if ImGui wants to capture the stick input (cursor mode active)
IMGUI_IMPL_API bool     ImGui_ImplGCPad_WantCapturePad();

#endif // IMGUI_ENABLED
