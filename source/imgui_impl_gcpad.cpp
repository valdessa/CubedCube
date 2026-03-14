// imgui_impl_gcpad.cpp
// ImGui Backend for Nintendo GameCube Controller (PAD)
// Maps the left stick to a virtual mouse cursor and buttons to mouse clicks.

#ifdef IMGUI_ENABLED

#include <common.h>
#include "imgui_impl_gcpad.h"
#include <ogc/gx.h>
#include <ogc/pad.h>
#include <renderer.h>

using namespace poyo;

// Backend data
struct ImGui_ImplGCPad_Data {
    float   CursorX;
    float   CursorY;
    float   CursorSpeed;
    bool    WantCapture;

    ImGui_ImplGCPad_Data() : CursorX(0), CursorY(0), CursorSpeed(300.0f), WantCapture(false) {}
};

static ImGui_ImplGCPad_Data* ImGui_ImplGCPad_GetBackendData() {
    return ImGui::GetCurrentContext() ? (ImGui_ImplGCPad_Data*)ImGui::GetIO().BackendPlatformUserData : nullptr;
}

bool ImGui_ImplGCPad_Init() {
    ImGuiIO& io = ImGui::GetIO();
    IMGUI_CHECKVERSION();
    IM_ASSERT(io.BackendPlatformUserData == nullptr && "Already initialized!");

    ImGui_ImplGCPad_Data* bd = IM_NEW(ImGui_ImplGCPad_Data)();
    io.BackendPlatformUserData = (void*)bd;
    io.BackendPlatformName = "imgui_impl_gcpad";

    // Start cursor at center of screen
    bd->CursorX = Renderer::ScreenWidth()  / 2.0f;
    bd->CursorY = Renderer::ScreenHeight() / 2.0f;

    // Enable gamepad navigation
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

    // Draw a software cursor so the user can see where the virtual mouse is.
    // Essential on GameCube since there's no hardware pointer.
    io.MouseDrawCursor = true;

    return true;
}

void ImGui_ImplGCPad_Shutdown() {
    ImGuiIO& io = ImGui::GetIO();
    ImGui_ImplGCPad_Data* bd = ImGui_ImplGCPad_GetBackendData();
    IM_ASSERT(bd != nullptr && "No platform backend to shutdown!");

    io.BackendPlatformName = nullptr;
    io.BackendPlatformUserData = nullptr;
    IM_DELETE(bd);
}

void ImGui_ImplGCPad_NewFrame(float deltaTime, bool imguiMode) {
    ImGuiIO& io = ImGui::GetIO();
    ImGui_ImplGCPad_Data* bd = ImGui_ImplGCPad_GetBackendData();
    IM_ASSERT(bd != nullptr && "Context or backend not initialized!");

    // Display size
    io.DisplaySize = ImVec2((float)Renderer::ScreenWidth(), (float)Renderer::ScreenHeight());
    io.DeltaTime   = deltaTime > 0.0f ? deltaTime : (1.0f / 60.0f);

    bd->WantCapture = imguiMode;

    if (!imguiMode) {
        // Not in ImGui mode: don't send any mouse events
        io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
        return;
    }

    // Read stick input (range: -128 to 127)
    s8 stickX = PAD_StickX(0);
    s8 stickY = PAD_StickY(0);

    // Dead zone
    const s8 deadZone = 15;
    if (stickX > -deadZone && stickX < deadZone) stickX = 0;
    if (stickY > -deadZone && stickY < deadZone) stickY = 0;

    // Move cursor (Y is inverted: stick up = negative screen Y)
    float normalX = (float)stickX / 128.0f;
    float normalY = (float)stickY / 128.0f;
    bd->CursorX += normalX * bd->CursorSpeed * deltaTime;
    bd->CursorY -= normalY * bd->CursorSpeed * deltaTime; // invert Y

    // Clamp to screen bounds
    float w = (float)Renderer::ScreenWidth();
    float h = (float)Renderer::ScreenHeight();
    if (bd->CursorX < 0.0f) bd->CursorX = 0.0f;
    if (bd->CursorX > w)    bd->CursorX = w;
    if (bd->CursorY < 0.0f) bd->CursorY = 0.0f;
    if (bd->CursorY > h)    bd->CursorY = h;

    // Mouse position
    io.AddMousePosEvent(bd->CursorX, bd->CursorY);

    // Mouse buttons: A = left click, B = right click
    u16 held    = PAD_ButtonsHeld(0);
    io.AddMouseButtonEvent(0, (held & PAD_BUTTON_A) != 0);   // Left click
    io.AddMouseButtonEvent(1, (held & PAD_BUTTON_B) != 0);   // Right click

    // Scroll: L/R triggers
    u8 triggerL = PAD_TriggerL(0);
    u8 triggerR = PAD_TriggerR(0);
    const u8 triggerThreshold = 100;
    float scrollY = 0.0f;
    if (triggerR > triggerThreshold) scrollY -= 1.0f;  // Scroll down
    if (triggerL > triggerThreshold) scrollY += 1.0f;  // Scroll up
    if (scrollY != 0.0f)
        io.AddMouseWheelEvent(0.0f, scrollY);

    // Gamepad navigation keys (D-Pad)
    u16 down = PAD_ButtonsDown(0);
    u16 up   = PAD_ButtonsUp(0);

    #define MAP_BUTTON(KEY, PAD_BTN) \
        if (down & (PAD_BTN)) io.AddKeyEvent(KEY, true); \
        if (up   & (PAD_BTN)) io.AddKeyEvent(KEY, false);

    MAP_BUTTON(ImGuiKey_GamepadDpadUp,    PAD_BUTTON_UP);
    MAP_BUTTON(ImGuiKey_GamepadDpadDown,  PAD_BUTTON_DOWN);
    MAP_BUTTON(ImGuiKey_GamepadDpadLeft,  PAD_BUTTON_LEFT);
    MAP_BUTTON(ImGuiKey_GamepadDpadRight, PAD_BUTTON_RIGHT);

    #undef MAP_BUTTON
}

bool ImGui_ImplGCPad_WantCapturePad() {
    ImGui_ImplGCPad_Data* bd = ImGui_ImplGCPad_GetBackendData();
    return bd ? bd->WantCapture : false;
}

#endif // IMGUI_ENABLED
