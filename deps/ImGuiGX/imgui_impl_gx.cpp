//===============================================================================
// name: imgui_impl_gx.cpp
// date: 15/03/2026
// auth: Sebastián Valdés
// desc: ImGui Backend for Nintendo GameCube GX (fixed-function pipeline)
// ref:  Based on imgui_impl_opengl2
//===============================================================================

#include "imgui_impl_gx.h"
#include <ogc/gx.h>
#include <ogc/video.h>
#include <ogc/cache.h>
#include <malloc.h>
#include <string.h>

// GX texture wrapper
struct GXImGuiTexture {
    GXTexObj    texObj;
    void*       data;       // swizzled RGBA8 data (32-byte aligned), nullptr if borrowed
    int         width;
    int         height;
    bool        owned;      // true = we allocated data (ImGui font atlas), false = borrowed (user GXTexObj)
};

// Backend data
struct ImGui_ImplGX_Data {
    ImGui_ImplGX_Data() { memset((void*)this, 0, sizeof(*this)); }
};

static ImGui_ImplGX_Data* ImGui_ImplGX_GetBackendData() {
    return ImGui::GetCurrentContext() ? (ImGui_ImplGX_Data*)ImGui::GetIO().BackendRendererUserData : nullptr;
}

// Convert ImGui RGBA32 pixels (ImU32 packed) to GX tiled RGBA8 format.
// GX stores RGBA8 in 4x4 tiles: first 32 bytes = AR pairs, next 32 bytes = GB pairs.
// Uses ImU32 reads + bit shifts so the extraction is endianness-safe (GameCube is big-endian).
static void SwizzleRGBA8(const u8* src, u8* dst, int width, int height) {
    const ImU32* pixels = (const ImU32*)src;
    for (int y = 0; y < height; y += 4) {
        for (int x = 0; x < width; x += 4) {
            // AR block (32 bytes: 4 rows x 4 cols x 2 bytes)
            for (int row = 0; row < 4; row++) {
                for (int col = 0; col < 4; col++) {
                    int px = x + col;
                    int py = y + row;
                    if (px < width && py < height) {
                        ImU32 p = pixels[py * width + px];
                        *dst++ = (p >> IM_COL32_A_SHIFT) & 0xFF; // A
                        *dst++ = (p >> IM_COL32_R_SHIFT) & 0xFF; // R
                    } else {
                        *dst++ = 0; // A
                        *dst++ = 0; // R
                    }
                }
            }
            // GB block (32 bytes)
            for (int row = 0; row < 4; row++) {
                for (int col = 0; col < 4; col++) {
                    int px = x + col;
                    int py = y + row;
                    if (px < width && py < height) {
                        ImU32 p = pixels[py * width + px];
                        *dst++ = (p >> IM_COL32_G_SHIFT) & 0xFF; // G
                        *dst++ = (p >> IM_COL32_B_SHIFT) & 0xFF; // B
                    } else {
                        *dst++ = 0; // G
                        *dst++ = 0; // B
                    }
                }
            }
        }
    }
}

// Round up to next multiple of 4 (required for GX tile alignment)
static int AlignTo4(int v) {
    return (v + 3) & ~3;
}

bool ImGui_ImplGX_Init() {
    ImGuiIO& io = ImGui::GetIO();
    IMGUI_CHECKVERSION();
    IM_ASSERT(io.BackendRendererUserData == nullptr && "Already initialized!");

    ImGui_ImplGX_Data* bd = IM_NEW(ImGui_ImplGX_Data)();
    io.BackendRendererUserData = (void*)bd;
    io.BackendRendererName = "imgui_impl_gx";
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;

    // Setup GX_VTXFMT3 for ImGui rendering, because yes :3
    GX_SetVtxAttrFmt(GX_VTXFMT3, GX_VA_POS,  GX_POS_XY,   GX_F32,   0);
    GX_SetVtxAttrFmt(GX_VTXFMT3, GX_VA_CLR0, GX_CLR_RGBA,  GX_RGBA8, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT3, GX_VA_TEX0, GX_TEX_ST,    GX_F32,   0);

    return true;
}

void ImGui_ImplGX_Shutdown() {
    ImGuiIO& io = ImGui::GetIO();
    ImGui_ImplGX_Data* bd = ImGui_ImplGX_GetBackendData();
    IM_ASSERT(bd != nullptr && "No renderer backend to shutdown!");

    // Destroy all managed textures
    ImGuiPlatformIO& platform_io = ImGui::GetPlatformIO();
    for (int i = 0; i < platform_io.Textures.Size; i++)
        if (platform_io.Textures[i]->TexID != ImTextureID_Invalid)
            ImGui_ImplGX_UpdateTexture(platform_io.Textures[i]);

    io.BackendRendererName = nullptr;
    io.BackendRendererUserData = nullptr;
    io.BackendFlags &= ~ImGuiBackendFlags_RendererHasTextures;
    IM_DELETE(bd);
}

void ImGui_ImplGX_NewFrame() {
    ImGui_ImplGX_Data* bd = ImGui_ImplGX_GetBackendData();
    IM_ASSERT(bd != nullptr && "Context or backend not initialized!");
}

static void ImGui_ImplGX_SetupRenderState(ImDrawData* draw_data) {
    int fb_width  = (int)(draw_data->DisplaySize.x * draw_data->FramebufferScale.x);
    int fb_height = (int)(draw_data->DisplaySize.y * draw_data->FramebufferScale.y);

    // Vertex descriptor for ImGui
    GX_ClearVtxDesc();
    GX_SetVtxDesc(GX_VA_POS,  GX_DIRECT);
    GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT);

    // Blending: src_alpha, 1-src_alpha
    GX_SetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);

    // Disable depth test
    GX_SetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);

    // No backface culling
    GX_SetCullMode(GX_CULL_NONE);

    // Alpha: pass everything
    GX_SetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);

    // Do NOT set GX_SetZCompLoc(GX_TRUE) here — it causes depth to be written
    // BEFORE alpha test, which can conflict with outline/edge detection systems
    // that rely on the EFB alpha channel as an ID map.

    // Prevent ImGui from writing to the EFB alpha channel.
    GX_SetAlphaUpdate(GX_FALSE);

    // 1 channel, vertex color, no lighting
    GX_SetNumChans(1);
    GX_SetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);

    // 1 TEV stage: MODULATE (vertex color * texture)
    GX_SetNumTevStages(1);
    GX_SetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);

    // 1 texgen, identity matrix
    GX_SetNumTexGens(1);
    GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);

    // Disable manual texture coord scaling (ImGui uses float 0..1 UVs)
    GX_SetTexCoordScaleManually(GX_TEXCOORD0, GX_FALSE, 0, 0);

    // Orthographic projection
    Mtx44 projection;
    guOrtho(projection,
            draw_data->DisplayPos.y,
            draw_data->DisplayPos.y + draw_data->DisplaySize.y,
            draw_data->DisplayPos.x,
            draw_data->DisplayPos.x + draw_data->DisplaySize.x,
            0.0f, 1.0f);
    GX_LoadProjectionMtx(projection, GX_ORTHOGRAPHIC);

    // Identity model-view matrix
    Mtx modelview;
    guMtxIdentity(modelview);
    GX_LoadPosMtxImm(modelview, GX_PNMTX0);

    // Viewport
    GX_SetViewport(0.0f, 0.0f, (f32)fb_width, (f32)fb_height, 0.0f, 1.0f);

    // Scissor (full screen initially)
    GX_SetScissor(0, 0, fb_width, fb_height);
}

void ImGui_ImplGX_RenderDrawData(ImDrawData* draw_data) {
    // Avoid rendering when minimized
    int fb_width  = (int)(draw_data->DisplaySize.x * draw_data->FramebufferScale.x);
    int fb_height = (int)(draw_data->DisplaySize.y * draw_data->FramebufferScale.y);
    if (fb_width <= 0 || fb_height <= 0)
        return;

    // Update textures
    if (draw_data->Textures != nullptr) {
        for (ImTextureData* tex : *draw_data->Textures) {
            if (tex->Status != ImTextureStatus_OK)
                ImGui_ImplGX_UpdateTexture(tex);
        }
    }

    // Setup render state
    ImGui_ImplGX_SetupRenderState(draw_data);

    // Render command lists
    ImVec2 clip_off   = draw_data->DisplayPos;
    ImVec2 clip_scale = draw_data->FramebufferScale;

    for (int n = 0; n < draw_data->CmdListsCount; n++) {
        const ImDrawList* cmd_list   = draw_data->CmdLists[n];
        const ImDrawVert* vtx_buffer = cmd_list->VtxBuffer.Data;
        const ImDrawIdx*  idx_buffer = cmd_list->IdxBuffer.Data;

        for (int cmd_i = 0; cmd_i < cmd_list->CmdBuffer.Size; cmd_i++) {
            const ImDrawCmd* pcmd = &cmd_list->CmdBuffer[cmd_i];

            if (pcmd->UserCallback) {
                if (pcmd->UserCallback == ImDrawCallback_ResetRenderState)
                    ImGui_ImplGX_SetupRenderState(draw_data);
                else
                    pcmd->UserCallback(cmd_list, pcmd);
                continue;
            }

            // Clip rectangle
            ImVec2 clip_min((pcmd->ClipRect.x - clip_off.x) * clip_scale.x,
                            (pcmd->ClipRect.y - clip_off.y) * clip_scale.y);
            ImVec2 clip_max((pcmd->ClipRect.z - clip_off.x) * clip_scale.x,
                            (pcmd->ClipRect.w - clip_off.y) * clip_scale.y);

            if (clip_max.x <= clip_min.x || clip_max.y <= clip_min.y)
                continue;

            // GX scissor
            GX_SetScissor(
                (u32)clip_min.x,
                (u32)clip_min.y,
                (u32)(clip_max.x - clip_min.x),
                (u32)(clip_max.y - clip_min.y)
            );

            // Bind texture
            ImTextureID tex_id = pcmd->GetTexID();
            if (tex_id != ImTextureID_Invalid) {
                GXImGuiTexture* gx_tex = (GXImGuiTexture*)(intptr_t)tex_id;
                GX_LoadTexObj(&gx_tex->texObj, GX_TEXMAP0);
            }

            // Draw indexed triangles
            // GX doesn't have index buffers, so we dereference manually
            unsigned int elem_count = pcmd->ElemCount;
            unsigned int idx_offset = pcmd->IdxOffset;
            unsigned int vtx_offset = pcmd->VtxOffset;

            GX_Begin(GX_TRIANGLES, GX_VTXFMT3, elem_count);
            for (unsigned int i = 0; i < elem_count; i++) {
                const ImDrawVert& v = vtx_buffer[idx_buffer[idx_offset + i] + vtx_offset];
                GX_Position2f32(v.pos.x, v.pos.y);
                GX_Color4u8(
                    (v.col >> IM_COL32_R_SHIFT) & 0xFF,
                    (v.col >> IM_COL32_G_SHIFT) & 0xFF,
                    (v.col >> IM_COL32_B_SHIFT) & 0xFF,
                    (v.col >> IM_COL32_A_SHIFT) & 0xFF
                );
                GX_TexCoord2f32(v.uv.x, v.uv.y);
            }
            GX_End();
        }
    }

    // Restore alpha update state
    GX_SetScissor(0, 0, fb_width, fb_height);
    GX_SetAlphaUpdate(GX_TRUE);
}

void ImGui_ImplGX_UpdateTexture(ImTextureData* tex) {
    if (tex->Status == ImTextureStatus_WantCreate) {
        // Align dimensions to 4 for GX tile format
        int aligned_w = AlignTo4(tex->Width);
        int aligned_h = AlignTo4(tex->Height);
        int data_size = aligned_w * aligned_h * 4; // RGBA8 = 4 bytes per pixel

        GXImGuiTexture* gx_tex = (GXImGuiTexture*)memalign(32, sizeof(GXImGuiTexture));
        memset(gx_tex, 0, sizeof(GXImGuiTexture));
        gx_tex->width  = tex->Width;
        gx_tex->height = tex->Height;
        gx_tex->data   = memalign(32, data_size);
        gx_tex->owned  = true;

        // Swizzle RGBA8 to GX tiled format
        const u8* pixels = (const u8*)tex->GetPixels();
        SwizzleRGBA8(pixels, (u8*)gx_tex->data, tex->Width, tex->Height);
        DCFlushRange(gx_tex->data, data_size);

        // Init GX texture object
        GX_InitTexObj(&gx_tex->texObj, gx_tex->data,
                      aligned_w, aligned_h,
                      GX_TF_RGBA8, GX_CLAMP, GX_CLAMP, GX_FALSE);
        GX_InitTexObjFilterMode(&gx_tex->texObj, GX_LINEAR, GX_LINEAR);
        GX_InvalidateTexAll();

        tex->SetTexID((ImTextureID)(intptr_t)gx_tex);
        tex->SetStatus(ImTextureStatus_OK);
    }
    else if (tex->Status == ImTextureStatus_WantUpdates) {
        GXImGuiTexture* gx_tex = (GXImGuiTexture*)(intptr_t)tex->TexID;
        if (gx_tex == nullptr) return;

        // For partial updates, re-swizzle the entire texture
        // (GX tiled format makes partial updates complex)
        int aligned_w = AlignTo4(tex->Width);
        int aligned_h = AlignTo4(tex->Height);
        int data_size = aligned_w * aligned_h * 4;

        const u8* pixels = (const u8*)tex->GetPixels();
        SwizzleRGBA8(pixels, (u8*)gx_tex->data, tex->Width, tex->Height);
        DCFlushRange(gx_tex->data, data_size);
        GX_InvalidateTexAll();

        tex->SetStatus(ImTextureStatus_OK);
    }
    else if (tex->Status == ImTextureStatus_WantDestroy) {
        GXImGuiTexture* gx_tex = (GXImGuiTexture*)(intptr_t)tex->TexID;
        if (gx_tex) {
            if (gx_tex->owned && gx_tex->data) free(gx_tex->data);
            free(gx_tex);
        }
        tex->SetTexID(ImTextureID_Invalid);
        tex->SetStatus(ImTextureStatus_Destroyed);
    }
}

ImTextureID ImGui_ImplGX_WrapTexture(GXTexObj* texObj, int width, int height) {
    GXImGuiTexture* gx_tex = (GXImGuiTexture*)memalign(32, sizeof(GXImGuiTexture));
    memset(gx_tex, 0, sizeof(GXImGuiTexture));
    memcpy(&gx_tex->texObj, texObj, sizeof(GXTexObj));
    gx_tex->width  = width;
    gx_tex->height = height;
    gx_tex->data   = nullptr;   // we dont own the pixel data
    gx_tex->owned  = false;
    return (ImTextureID)(intptr_t)gx_tex;
}

void ImGui_ImplGX_DestroyTexture(ImTextureID texID) {
    GXImGuiTexture* gx_tex = (GXImGuiTexture*)(intptr_t)texID;
    if (gx_tex) {
        // Never free data for borrowed textures
        free(gx_tex);
    }
}
