# Inline Direct3D in the decompiled game code (agent p2)

The Xbox build was linked with LTCG against the D3D8 library, so many game functions contain the XDK's inline
D3D code: they read `D3D__pDevice` (316FE8) and write NV2A push-buffer methods (`m_pPut` / `m_pThreshold`,
`D3D_MakeRequestedSpace` 30A170) or fields of the device, or the library's state arrays.  On the Vita there is no
push buffer and no XDK device, so every such place now calls a named function of `src/common/inline_d3d.h`:

- test build (`DECOMP_TEST`): `static inline`, the original's exact effect on memory (difftests unchanged);
- Vita build: out of line in `src/platform/vita/gxm/inline_d3d.c` (the same code compiled once with `INLINE_D3D_IMPL`):
  the GXM backend (p1, gxm_d3d.c) keeps the XDK's device layout at `D3D__pDevice` and the library's data block at the
  original addresses' layout, and interprets the NV2A methods put into its push buffer (gxm_push.c).  Every inline
  site is now one call, so a direct path (e.g. immediate-mode vertices straight into a vertex ring, no method
  encoding) can replace any of these functions in inline_d3d.c without touching game code.

Grep check: `grep -rnE "m_pPut|D3D__pDevice->|DEVICE_(FIELD|WORD|AT)" src --include=*.c --include=*.h` finds only
`src/common/inline_d3d.h` and the `m_pPut` member of `d3d8_xbox_c2.h`'s struct.  The only remaining uses of
`D3D__pDevice` pass it back to the library (`D3DDevice_KickOff(D3D__pDevice)`, `D3D_SetStateVB(D3D__pDevice, 0)`) or
test it for NULL (DirtyDisc_ShowScreen); on the Vita it is the backend's device.

## Named functions (src/common/inline_d3d.h)

| function | XDK / NV2A meaning |
|---|---|
| D3DDevice_SetVertexData2f_X(reg, a, b) | inline SetVertexData2f: NV097 SET_VERTEX_DATA2F_M(reg) = 0x81880 + 8 reg; reg 0 (POSITION) emits a vertex; 9..12 texcoord 0..3 |
| D3DDevice_SetVertexData4f_X(reg, a, b, c, d) | inline SetVertexData4f: reg D3DVSDE_VERTEX (-1) = NV097 SET_VERTEX4F 0x101518 (emits a vertex), else SET_VERTEX_DATA4F_M 0x101A00 + 16 reg (2 normal, 3 diffuse) |
| D3DDevice_SetVertexData4ub_X(reg, packed) | inline SetVertexData4ub: SET_VERTEX_DATA4UB 0x41940 + 4 reg, packed = a \| b<<8 \| c<<16 \| d<<24 |
| D3DDevice_SetVertexDataColor_X(reg, argb) | inline SetVertexDataColor: the same method with a D3DCOLOR swizzled to ABGR |
| D3DDevice_Begin_X(primitive) | inline D3DDevice_Begin: D3D_LazySetState, SET_BEGIN_END (0x417FC) = primitive, device flags \|= 0x800 (D3DDevice_End 308820 is the library's) |
| D3DDevice_BeginInlineArray_X(prim, count, dwords) / D3DDevice_EndInlineArray_X(end) | inline DrawVerticesUP as R_StudioDrawMesh writes it: SET_BEGIN_END, INLINE_ARRAY (0x40001818 + n<<18) of count vertices, SET_BEGIN_END 0 |
| D3DDevice_SetTextureState_BorderColor_X / _ColorKeyColor_X(stage, v) | inline SetTextureStageState(BORDERCOLOR / COLORKEYCOLOR): NV097 0x41B24 + 0x40 stage / 0x40AE0 + 4 stage, and D3D__TextureState |
| D3DDevice_SetRenderState_PSTextureModes_X(v) | inline SetRenderState(D3DRS_PSTEXTUREMODES): device +790, dirty 0x4000, D3D__RenderState[0x88] |
| D3DDevice_SetTextureNull_X(stage) | inline SetTexture(stage, NULL): release of the old texture at the current fence, NV097 0x41B0C + 0x40 stage = 0 (texture off), device +0C + 4 stage = 0x80000000, dirty 0x4800 |
| D3DVertexBuffer_Lock_X(vb) | inline IDirect3DVertexBuffer8::Lock: NV097 BREAK_VERTEX_BUFFER_CACHE (0x41710), D3D_BlockOnTime, CPU address |
| D3DDevice_SetPixelShaderProgram_X(def) | inline SetPixelShaderProgram: the device's own shader object (+924 {1, 0, def}) to SetPixelShader |
| D3DDevice_SetGammaRamp_X(ramp) | inline SetGammaRamp as the game uses it: ramp of the next flip (+1E04 [2][768], dirty +2404, current +240C, swaps +2478), only when it differs |
| D3DDevice_TransformPtr_X(state) | the device's transform (+C60 + 0x40 state), read and written in place (GetTransform inline, and SetTransform for texture / view / world without a push) |
| D3DDevice_ViewportPtr_X() | the device's viewport (+EE0, GetViewport inline) |
| D3DDevice_PeekTexture_X(stage) | the device's texture of a stage (+F88); the GetTexture AddRef / Release stays in the game code (resource headers are game memory) |
| D3DDevice_GetVertexShader_X / GetPixelShader_X() | +798 / +784 (GetVertexShader / GetPixelShader inline) |
| D3DDevice_GetFlags_X() / D3D_GetDeviceFlags_X() | m_Flags of *D3D__pDevice / of the static D3D__Device (314B48), 0x10 = pure device (GetCreationParameters) |
| D3DDevice_PeekRenderTarget_X / PeekDepthStencil_X / PeekFrameBuffer_X() | +1A04 / +1A08 / +1A14 (GetRenderTarget / GetDepthStencilSurface / GetBackBuffer without the reference) |
| D3DDevice_GetPresentFlags_X / GetOddField_X() | +1DDC / +1DF8 (interlaced field of the screen-space offset) |
| D3DDevice_GetOverlayUpdateStatus_X() | inline GetOverlayUpdateStatus: +2410 != +1DE8 |
| D3DDevice_IsFencePending_X(fence) | inline IsFencePending: m_CpuTime - fence < m_CpuTime - *m_pGpuTime |
| D3DDevice_GetCpuTime_X() | m_CpuTime (+2C) |

## Every place (function, file, what it does in D3D terms -> named function)

| function | file | D3D | now |
|---|---|---|---|
| glColor3f 070260, glColor4f 070550, glColor4fv 0705C0 | engine/xgl_w44.c | SetVertexData4f(DIFFUSE) | SetVertexData4f_X(3) |
| glColor3ub 0702D0, glColor3ubv 070370 | engine/xgl_w44.c | SetVertexData4ub(DIFFUSE, r g b 255) | SetVertexData4ub_X(3) |
| glNormal3fv 071CD0 | engine/xgl_w44.c | SetVertexData4f(NORMAL, x y z 0) | SetVertexData4f_X(2) |
| glTexCoord2f 071890 | engine/xgl_w44.c | SetVertexData2f(TEXCOORD0 + stage) (x128 on stages > 0) | SetVertexData2f_X |
| glVertex2f 071D40 | engine/xgl_w44.c | SetVertexData2f(POSITION) | SetVertexData2f_X(0) |
| glVertex3f 071D90, glVertex3fv 071E00 | engine/xgl_w44.c | SetVertexData4f(VERTEX, x y z 1) | SetVertexData4f_X(-1) |
| XGL_SetRenderState 06ECA0 | engine/xgl_w44.c | inline SetRenderState: PSTEXTUREMODES device field | SetRenderState_PSTextureModes_X |
| glDepthRange 0707F0, glViewport 072070 | engine/xgl_w44.c | GetViewport inline (+EE0) | ViewportPtr_X |
| glGetFloatv 0711E0 | engine/xgl_w44.c | GetTransform(WORLD / PROJECTION) inline | TransformPtr_X |
| glBegin 06FF60, glDrawArrays 071EC0 | engine/xgl_w46.c | D3DDevice_Begin inline | Begin_X |
| glMTexCoord2fSGIS 072F80 | engine/xgl_w46.c | SetVertexData2f(TEXCOORD0 / 1) | SetVertexData2f_X |
| glDisable 070870, glEnable 070C20, glPolygonOffset 071400 | engine/xgl_w46.c | GetViewport inline (MaxZ) | ViewportPtr_X |
| glPushMatrix 0715C0 | engine/xgl_w46.c | GetTransform(current) inline | TransformPtr_X |
| XGL_CreateContext 0720E0 | engine/xgl_w49.c | view / world transforms set to identity in place; GetViewport | TransformPtr_X, ViewportPtr_X |
| XGL_PushTexCoord2 / DT_SetTextureCoordinates 014340 | engine/detail_w50.c | SetVertexData2f(TEXCOORD2) (NV097 0x818D8) | SetVertexData2f_X(11) |
| DT_SetTextureMatrix (in DT_BindDetailTexture 014530) | engine/detail_w50.c | SetTransform(TEXTURE2) in place | TransformPtr_X(4) |
| DT_BindDetailTexture 014530 | engine/detail_w50.c | GetTexture(2) inline | PeekTexture_X |
| D3D_ApplyRenderState (water, D3DStateBlock_Apply) | engine/water_w50.c | inline SetRenderState: PSTEXTUREMODES | SetRenderState_PSTextureModes_X |
| D3D_ApplyTextureState (water, state blocks) | engine/water_w50.c | inline SetTextureStageState: BORDERCOLOR / COLORKEYCOLOR push | SetTextureState_BorderColor_X / _ColorKeyColor_X |
| D3D_GetTextureNoRef (Water_SaveState 015400, D3DStateBlock_Capture 0124A0) | engine/water_w50.c | GetTexture + Release inline | PeekTexture_X |
| Water_SaveState 015400 | engine/water_w50.c | GetVertexShader / GetPixelShader inline | GetVertexShader_X / GetPixelShader_X |
| D3DStateBlock_Capture 0124A0, D3DStateBlock_Apply 012630 | engine/d3dstate_w50.c | Get*Shader inline; pure-device test of D3D__Device | Get*Shader_X, D3D_GetDeviceFlags_X |
| R_SetBrushPixelShader 0503D0 | engine/gl_rsurf_w28.c | SetPixelShaderProgram inline (brush programs 3290C8 / 328FD8) | SetPixelShaderProgram_X |
| R_StudioDrawChromeMesh 091610 | engine/r_studio_c2.c | SetVertexData2f(TEXCOORD0), SetVertexDataColor(DIFFUSE), SetVertexData4f(VERTEX) | the three _X |
| R_StudioDrawMesh 091990 | engine/r_studio_c2.c | DrawVerticesUP inline: one inline array per strip / fan (x y z, colour, s t) | BeginInlineArray_X / EndInlineArray_X |
| LoadScreen_DrawBar 0C2BC0 | engine/loadscreen_draw_c2.c | glBegin inline (Begin), glVertex2f inline | Begin_X, SetVertexData2f_X |
| PostEffect_* (postfx_c2.c: D3DDevice_GetRenderTarget / GetDepthStencil, SetTexture(k, NULL), SetRenderState, SetTextureStageState inlined; PostEffect_SaveStates 0C06D0 GetTexture) | engine/postfx_c2.c | device fields +1A04 / +1A08 / +F88 / +790, push methods | Peek*_X, SetTextureNull_X, PSTextureModes_X, BorderColor_X / ColorKeyColor_X |
| D3DDevice_ClearTexture (resource_c2.c 183), D3DDevice_GetOverlayUpdateStatus (movie_c2.c) | engine/d3d_types_c2.h | SetTexture(stage, NULL) / GetOverlayUpdateStatus inline | SetTextureNull_X, GetOverlayUpdateStatus_X |
| DynamicGamma_* (dynamicgamma_c2.c), PostEffects (posteffects_c2.c) | engine/posteffects_c2.h | render target / depth / back buffer fields | Peek*_X |
| setGammaRamp (dynamicgamma_c2.c, posteffects_c2.c) | engine/gammaramp_c2.h | SetGammaRamp inline | SetGammaRamp_X |
| GL_SaveViewProjection 094020 | engine/tri_api_c2.c | GetTransform(WORLD, PROJECTION) | TransformPtr_X |
| Sys_VID_FlipScreen 0ACFE0 (FencePending) | engine/vid_d3d_c2.c | IsFencePending inline | IsFencePending_X |
| VertexBuffer_Lock (vid_d3d, studio_mesh, brush_mesh, world_mesh) | cl_dll/d3d8_xbox_c2.h | VertexBuffer::Lock inline | D3DVertexBuffer_Lock_X |
| SetVertexShaderConstant (studio / brush / world mesh) | cl_dll/d3d8_xbox_c2.h | SetVertexShaderConstant inline: shadow copy unless pure | D3D_GetDeviceFlags_X |
| TransposedWorldViewProjection (StudioMesh_Draw 194E80, BrushMesh_Draw 196240) | cl_dll/d3d8_xbox_c2.h | GetTransform x3 | TransformPtr_X |
| CMiniMem_ProcessAll 1F9F80 | cl_dll/particleman_c2.c | GetTransform x3 | TransformPtr_X |
| StudioMesh_Draw 194E80 | cl_dll/studio_mesh_c2.c | GetTransform(WORLD) (inverse) | TransformPtr_X |
| WorldMesh_Draw 1986E0 | cl_dll/world_mesh_c2.c | GetTransform x3 | TransformPtr_X |
| SetPixelShaderProgram (WorldMesh_*) | cl_dll/world_mesh_c2.c | SetPixelShaderProgram inline | SetPixelShaderProgram_X |
| D3DDevice_Begin / D3DDevice_SetVertex4f (d3d_begin_c2.h users: xboxui) | ui/d3d_begin_c2.h | Begin, SetVertexData4f(VERTEX) inline | Begin_X, SetVertexData4f_X |
| LiveSkin_DrawPicture 0DFCB0 (D3DDevice_Begin_, TexCoord, Vertex) | ui/live_skin_c2.c | Begin, SetVertexData2f(TEXCOORD0), SetVertexData4f(VERTEX) | the _X |
| LiveSkin_BeginRender 0E0410 (Device_GetDepthStencil, field offset) | ui/live_skin_c2.c | GetDepthStencilSurface, present flags, odd field | PeekDepthStencil_X, GetPresentFlags_X, GetOddField_X |
| XFont_DrawText 0BCBC0 | ui/xfont_c2.c | GetTexture(0), GetVertexShader, GetPixelShader inline | PeekTexture_X, Get*Shader_X |
| CXBFont_CreateFromTexture 0B9490 | ui/xbfont_c2.c | GetCreationParameters (pure device) | GetFlags_X |
| RenderTarget_AddRef (Live_Render 0F4400) | ui/live_engine_c2.c | GetBackBuffer inline (+1A14) | PeekFrameBuffer_X |
| R_RenderScene (gl_rscene_w25.c) | engine/r_w25.h | D3D__RenderState[ZWRITEENABLE] written beside SetRenderState_Simple | D3D__RenderState[64] (was its own symbol) |

## State arrays (not hardware: kept as they are)

The XDK's inline SetRenderState / SetTextureStageState / SetVertexShaderConstant write the library's own arrays and
set dirty bits; D3D_LazySetState (310470) sends them at the next draw.  Game code does this in particleman_c2.c,
world_mesh_c2.c, xbox_util_c2.c, live_skin_c2.c, postfx_c2.c, dynamicgamma_c2.c, loadscreen_draw_c2.c, movie_c2.c,
vid_d3d_c2.c, detail_w50.c, water_w50.c, xbfont_c2.c, d3dstate_w50.c (and reads them to save / restore states).
These writes stay.  On the Vita the backend (p1, gxm_d3d.c) defines `D3D__RenderState`, `D3D__TextureState`,
`D3D__DirtyFlags`, `D3D__VertexShaderConstants`, `D3D__IndexData`, `D3D__PushBufferSize / SegmentSize`,
`D3D__Device(Flags)` and `D3D__pDevice` as one block with the original layout and applies the arrays lazily by the
dirty flags (bit per texture stage 0..3, 0x400 texture transform flags, 0x800 / 0x4000 combiners and PS texture modes,
0x1000..0x3000 fixed-function lighting / fog, per the D3D__DirtyFlagsRenderState 3282F8 / D3D__DirtyFlagsTextureState
3282D0 tables in xdata).  Note: XGL_CreateContext copies 255 render states from D3D__RenderState[1] (past the 0xA6
used ones), so the block must keep the original layout behind the array (it does).

Not D3D device access (left as they are): resource headers (`Common`, `Data`, `Lock` reference counts of textures,
surfaces, vertex buffers) are game memory with the XDK layout (the .xpr bundles contain them); the inline
CreatePixelShader of posteffects_c2.h (D3D_CreatePixelShader: an XMemAlloc'd {1, 1, &def, def} object) only builds
memory the backend reads through SetPixelShader.
