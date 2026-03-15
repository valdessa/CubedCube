#ifndef INCLUDE_RENDERER_H_
#define INCLUDE_RENDERER_H_ 1

namespace poyo {
    enum class BLEND_MODE;
    enum class VIDEO_MODE;
    enum class CULL_MODE;
    enum class DEPTH_MODE;
    enum class TEV_MODE;
    class Renderer {
     public:
        Renderer() = delete;
        ~Renderer() = delete;

        static int InitializeGX();
        static void Initialize();

        static void Exit();

         
        static void InitOutline();
        static void DrawOutline(GXColor outlineColor = {0, 0, 0, 255});
        static u16* getAlphaTexture();
        static GXTexObj& getAlphaTextureObj();

        static void Set3DMode(const class Camera& cam);
        static void Set2DMode();
        
        static void SetTextureCoordScaling(U8 unit, bool enable, U16 scaleX, U16 scaleY);
        static void SetBackgroundColour(U8 r, U8 g, U8 b, U8 a);

        static void SetCameraSettings(cFVec3& position, cFVec3& up, cFVec3& look);

        static void SetCullFace(CULL_MODE mode);
        static void SetBlend(BLEND_MODE mode);
        static void SetDepth(bool enable, DEPTH_MODE mode, bool update);
        static void SetTevOperation(u8 stage, TEV_MODE mode);

        static void EnableFog();
        static void DisableFog();
        
        static void SetAlphaTest(bool enable);

        static void BindTexture(GXTexObj& obj, U8 unit);

        static void SetLightOff();
        static void SetLightAmbient(U8 r, U8 g, U8 b, U8 a);
        static void SetLightDiffuse(U8 ID, cFVec3& pos, float distattn = 1.0f, float brightness = 1.0f, cUCVec4& color = UCVec4(255));

        static void ResetDrawCalls();
        static U32 DrawCalls();
        static U32 FacesDrawn();
        static void AddToFacesDrawn(U32 facesDrawn);
        static bool isAntialiased();
        static int ScreenWidth();
        static int ScreenHeight();
        static VIDEO_MODE VideoMode();
        static const Mtx& ViewMatrix();

        //Todo: make 1 only using one
        static void CalculateModelMatrix(Mtx& modelToFill, const Transform& trans);
        static void CalculateModelMatrix(Mtx& modelToFill, f32 posx, f32 posy, f32 posz);
        static void ObjectView(); //Only Camera View is Applied!!
        static void ObjectView(const Transform& trans);
        static void ObjectView(f32 posx, f32 posy, f32 posz,
                               f32 angx = 0, f32 angy = 0, f32 angz = 0,
                               f32 scalx = 1, f32 scaly = 1, f32 scalz = 1);
        
        static void PrepareToRenderInVX0(bool pos, bool nrm, bool clr, bool tex, bool clearVtxDesc = true);
        static void PrepareToRenderInVX2(bool pos, bool nrm, bool clr, bool tex);

        static void RenderBegin(U16 VertexCount);
        static void RenderEnd();
        
        static void RenderFace(const CubeFace& face, S8 x = 0, S8 y = 0, S8 z = 0);         // No Batching / Batching
        static void RenderFaceIndexed(const CubeFace& face, S8 x = 0, S8 y = 0, S8 z = 0);  // No Batching / Batching
        static void RenderCube(const Cubito& cube, cFVec3& worldPos = cFVec3(0), cFVec3& angle = cFVec3(0)); // No Batching
        
        static void RenderCubeVector(const Vector<Cubito>& cubes, U16 validBlocks);                        //Only for Batching
        static void RenderCubeVectorIndexed(const Vector<Cubito>& cubes, U16 validBlocks);                 //Only for Batching
        static void RenderFaceVector(const Vector<Pair<CubeFace, USVec3>>& faces, U16 validBlocks);        //Only for Batching
        static void RenderFaceVectorIndexed(const Vector<Pair<CubeFace, USVec3>>& faces, U16 validBlocks); //Only for Batching
        static void RenderBoundingBox(S16 originX, S16 originY, S16 originZ, U16 sizeX, U16 sizeY, cUCVec3& color, bool RenderCross = false);

        static void RenderSphere(f32 r, int lats, int longs, bool filled, u32 col);

        static void DrawTextureDebug(GXTexObj& texObj, f32 x, f32 y, f32 width, f32 height);
        
        static void CallDisplayList(void* list, U32 size);

        static void RenderGX(bool VSYNC);
    };

    enum class BLEND_MODE {
        ALPHA  = 0,    /**< Alpha Blending. */
        ADD    = 1,    /**< Additive Blending. */
        SCREEN = 2,    /**< Alpha Light Blending. */
        MULTI  = 3,    /**< Multiply Blending. */
        INV    = 4,    /**< Invert Color Blending. */
        MODE_OFF
    };

    enum class VIDEO_MODE {
        INTERLACE     = 0,		/*!< Video mode INTERLACED. */
        NON_INTERLACE = 1,		/*!< Video mode NON INTERLACED */
        PROGRESSIVE   = 2,		/*!< Video mode PROGRESSIVE. Special mode for higher quality */
        VIDEO_ERROR   = 3		
    };

    enum class CULL_MODE {
        MODE_NONE,
        MODE_BACK,
        MODE_FRONT,
        MODE_ALL,
    };

    enum class DEPTH_MODE {
        LEQUAL,
        LESS,
        EQUAL,
    };

    /**
     * @brief TEV operation modes for texture blending
     * 
     * These are the 5 simplified TEV configurations supported by GX_SetTevOp().
     * The TEV unit combines texture colors with previous colors/vertex colors.
     * 
     * For advanced operations (ADD, SUB, etc.), you need to use GX_SetTevColorIn/Op directly.
     */
    enum class TEV_MODE {
        /**
         * MODULATE: Multiply texture by vertex color
         * Formula: Cv = Cr * Ct; Av = Ar * At
         * 
         * Use for:
         * - Standard textured geometry with lighting
         * - Applying vertex colors to textures
         * - Darkening/brightening textures based on lighting
         * - Most common mode for 3D rendering
         * 
         * Example:
         * - White texture (255,255,255) * Gray vertex (128,128,128) = Gray result (128,128,128)
         * - Orange texture (255,128,0) * White light (255,255,255) = Orange result (255,128,0)
         * - Any texture * Black vertex (0,0,0) = Black (full shadow/darkness)
         * - Red texture (255,0,0) * Green vertex (0,255,0) = Black (0,0,0) - colors cancel out
         * 
         * Perfect for:
         * - Textured objects that respond to lighting
         * - Combining material color with light color
         * - Standard Phong/Lambert shading
         */
        MODULATE,
        
        /**
         * DECAL: Blend texture over previous color using texture alpha
         * Formula: Cv = (1-At)*Cr + At*Ct; Av = Ar
         * 
         * Use for:
         * - Projecting shadows onto surfaces
         * - Decals (stickers, bullet holes, dirt, graffiti)
         * - Overlaying semi-transparent textures
         * - Any effect where texture alpha controls blending strength
         * - Multi-pass rendering with transparency
         * 
         * Example (shadow projection):
         * - Previous: Bright floor RGB(200, 200, 200)
         * - Texture: Black shadow RGB(0, 0, 0) with alpha 180 (70% opaque)
         * - Calculation: (1-0.7)*200 + 0.7*0 = 0.3*200 = 60
         * - Result: Dark floor RGB(60, 60, 60) - shadow successfully applied!
         * 
         * Example (decal):
         * - Previous: Gray wall RGB(150, 150, 150)
         * - Texture: Red sticker RGB(255, 0, 0) with alpha 200 (78% opaque)
         * - Result: Red-tinted wall RGB(233, 33, 33) - decal blended onto wall
         * 
         * Key behavior:
         * - Texture alpha = 0 → Shows 100% previous color (no effect)
         * - Texture alpha = 255 → Shows 100% texture color (full replace)
         * - Texture alpha = 128 → Shows 50/50 blend
         * - Output alpha = Previous alpha (unchanged)
         */
        DECAL,
        
        /**
         * BLEND: Blend previous color with texture color using texture value
         * Formula: Cv = (1-Ct)*Cr + Ct; Av = At * Ar
         * 
         * Use for:
         * - Fog effects (blend scene with fog color)
         * - Color tinting/color grading
         * - Distance-based fading
         * - Environmental effects (heat shimmer, underwater tint)
         * 
         * Example (fog):
         * - Previous: Green grass RGB(100, 200, 100)
         * - Texture: White fog gradient (0 near, 255 far)
         * - Near (texture=0): (1-0)*grass + 0 = RGB(100,200,100) - no fog
         * - Far (texture=255): (1-1)*grass + 1 = RGB(1,1,1) ≈ white - full fog
         * 
         * Example (tint):
         * - Previous: Character RGB(180, 120, 80)
         * - Texture: Blue tint RGB(0, 0, 255) at 0.3 intensity
         * - Result: Slightly blue character RGB(126, 84, 131)
         * 
         * Note: Less common than MODULATE/DECAL
         * This mode is trickier to use correctly - experiment with values!
         */
        BLEND,
        
        /**
         * REPLACE: Output texture color directly, ignore everything else
         * Formula: Cv = Ct; Av = At
         * 
         * Use for:
         * - Debugging (view texture exactly as stored in memory)
         * - UI elements that don't need lighting (buttons, icons, text)
         * - Post-processing effects (fullscreen quads)
         * - Skybox rendering
         * - Video playback
         * - Any situation where lighting should not affect appearance
         * 
         * Example:
         * - Texture: Orange RGB(255, 128, 0)
         * - Vertex color: Green RGB(0, 255, 0)
         * - Previous: Blue RGB(0, 0, 255)
         * - Result: Orange RGB(255, 128, 0) - shows ONLY texture!
         * 
         * Ignores:
         * - Vertex colors completely
         * - Previous TEV stage colors
         * - Lighting calculations
         * - Material colors
         * 
         * Perfect for:
         * - "What does this texture actually look like?"
         * - Unlit surfaces (glowing screens, LEDs, UI)
         * - When you want pixel-perfect texture display
         */
        REPLACE,
        
        /**
         * PASSCLR: Pass through input color, ignore texture completely
         * Formula: Cv = Cr; Av = Ar
         * 
         * Use for:
         * - Untextured geometry (colored cubes, spheres, primitives)
         * - Debug wireframes and visualization
         * - Colored lines and points
         * - Vertex color-only rendering
         * - Flat-shaded polygons
         * - Gouraud shading without textures
         * 
         * Example:
         * - Vertex color: Red RGB(255, 0, 0)
         * - Texture: Blue RGB(0, 0, 255) [IGNORED]
         * - Result: Red RGB(255, 0, 0) - texture is completely ignored!
         * 
         * Example (gradient):
         * - Vertex 0: Red RGB(255, 0, 0)
         * - Vertex 1: Blue RGB(0, 0, 255)
         * - Result: Smooth red-to-blue gradient across polygon
         * 
         * Typical usage:
         * - Set GX_SetNumTexGens(0) - don't generate texture coordinates
         * - Set GX_SetTevOrder(..., GX_TEXCOORD_NULL, GX_TEXMAP_NULL, ...)
         * - Use this mode to render with vertex colors only
         * 
         * Common scenarios:
         * - Drawing colored bounding boxes for debugging
         * - Rendering simple UI shapes (rectangles, circles)
         * - Vertex-painted models without textures
         */
        PASSCLR
    };
    
}

#endif