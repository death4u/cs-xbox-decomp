# Hidden side effects of the XDK D3D library vs the Vita backend (p3, round 15)

The scissor defect (docs/v3k_triage.md) came from a side effect of the Xbox library that the backend did not
reproduce. This audit looks for the rest of that class: every D3D / XG entry point the platform supplies
(src/platform/provided.txt) whose original is in default.xbe.

**Method.**
* `python3 tools/d3d_audit.py [NAME ...]` disassembles each original function (address from
  docs/missing_named_lib.tsv, size from Ghidra) and lists:
  * the D3D functions it calls;
  * the NV2A push-buffer methods it writes;
  * the library globals it writes (D3D__RenderState, D3D__DirtyFlags, D3D__IndexData ...);
  * the device fields it writes.
* Every entry with a call to another entry point, a method outside its own purpose, or a write to shared state was
  then read in full (tools/disasm.py) and compared with our code. Our code is gxm_d3d.c, gxm_push.c and
  gxm_draw.c's apply_state / apply_viewport / clear.
* Not covered: 5 XGet* (XAPI, not D3D), and 5 names with no address in the tsv (D3DDevice_SetRenderState_MultiSampleMode0,
  D3DResource_BlockUntilNotBusy, D3DTexture_GetLevelData, D3D_EncodeFormat, XGUnswizzleRect). Our versions of those
  are plain.

**Ownership.** Everything found lives in gxm_d3d.c, gxm_draw.c or gxm_push.c, the files p1 and p2 are in. So
nothing is applied here: each item has the exact patch text. No change was made to a file nobody else is in, so
there was nothing to run through tests/host/run_null_gxm.sh.

## Ranked by likely visible impact

| # | entry point | Xbox side effect (evidence) | ours | impact | patch |
|---|---|---|---|---|---|
| 1 | D3DDevice_SetRenderTarget / D3DDevice_SetViewport | SetRenderTarget resets the viewport to the whole new target ({0,0,max,max,0,1} at 0x3135E0 → 304B10 → SetViewport, 305D12). SetViewport ends with SetScissors(0, FALSE, NULL) (306422) | **fixed by p1** (908dc94a, p1 branch) | high: the stale picture / 256x64 patch | done |
| 2 | D3DDevice_SetRenderTarget, SetRenderState_ZEnable, _StencilEnable, _StencilFail | The hardware depth test is `ZENABLE && a depth surface is bound` (305C8A–305CAE, 303B1D–303B38), and so is the stencil test (305CB1–305CD1, 303BF1–303C15). With SetRenderTarget(surface, NULL), depth and stencil tests are off whatever D3DRS_ZENABLE / STENCILENABLE say | apply_state (gxm_draw.c) uses RS_ZENABLE / RS_STENCILENABLE alone. A GXM scene without a depth surface still depth-tests in the tile against the background depth | latent, medium: every depth-less target pass. Today's passes (post effects, dynamic gamma) turn Z off themselves, so nothing visible yet; any other render-to-texture with the game's 3D state (water / reflection experiments, menus' 3D models) would lose pixels | P2 |
| 3 | D3DDevice_Reset | Waits for the GPU, rebuilds the device for the new parameters, then **SetRenderTarget(back buffer, depth)** and **Clear(0, NULL, ZBUFFER\|STENCIL, 0, 1.0, 0)** (305A03–305A1F) | logs and returns | low/medium: only the dirty-disc screen (DirtyDisc_ShowScreen, xbox_util_c2.c:265) calls it. On the Xbox it always draws to a cleared back buffer; here it draws into whatever target was bound (a post-effect texture if the read failed mid-frame) over the old picture | P3 |
| 4 | D3DDevice_Clear | No depth surface: the Z and stencil flags are dropped and the call returns if nothing is left (3098F2–3098FD). The cleared area is each rectangle (or the viewport) intersected with the viewport (309A50–309A97), and the scissors (surface / window clip) apply | rectangles ∩ viewport ∩ scissor: same. It clears depth / stencil even with no depth surface (in-tile only, nothing stored) | none visible. Only a wasted depth write | P4 (optional) |
| 5 | D3DDevice_SetIndices | Internal reference on the new index buffer (+0x80000), release of the old one with D3D_DestroyResource at zero (306621–306658). D3D__IndexData = the buffer's Data | no reference counting. D3D__IndexData = its CPU address (consistent: the game only adds offsets and passes it back) | latent: the game's index buffers are long-lived (mesh->indexBuffer, g_worldIndexBuffer). A buffer released while bound would be freed under the GPU | P5 |
| 6 | D3DDevice_SetShaderConstantMode | Records the mode (device +0x1928, flag 0x200 for NORESERVEDCONSTANTS). Going back to 96 constants: D3D__DirtyFlags \|= 0x1600, hardware constants 60–62 := {0,0.5,1,2}, {-1,0,1,2}, {0,0,-1,0} (from 0x31383C), the fixed-function matrices := identity (3074BE–3075A8) | no-op | none today: the translations (gxm/shaders/*_v.cg) read c[0..15], c[187..192] and c[a0+16..18], never 60–62. Keep in mind for a new vertex-program translation that uses D3D's reserved constants in 96-constant mode | note only |
| 7 | D3DDevice_Swap | With the "finish" flag: D3D__DirtyFlags \|= 0xFF1000 (309716): all texture / combiner state is re-sent next frame. Rotates the back buffers and moves the render target with them when the current target is the back buffer (309380) | the render worker re-sends only marked state; the backend's back-buffer rotation is internal and the game's g_back_surface stands for every buffer | none | — |
| 8 | D3DDevice_SetPixelShader | NULL re-enables the fixed-function combiners from the texture stages, reloads TFACTOR (calls SetRenderState_TextureFactor), writes D3D__DirtyFlags and the PS render state at D3D__RenderState+0x220 | select_fs builds the fixed-function program from the stages when the handle is 0; TFACTOR is read per draw | none | — |
| 9 | D3DDevice_SetRenderState_CullMode / _FrontFace | CULL_FACE = cullmode ≠ frontface ? BACK : FRONT, FRONT_FACE = frontface (3039E0, 303A60). Either way, faces with the winding of CULLMODE are culled, whatever FRONTFACE is | cull by CULLMODE's winding, FRONTFACE ignored | none (equivalent) | — |
| 10 | D3DDevice_SetTexture, SetStreamSource | Internal reference on the new resource, the old one released / destroyed at zero; D3D__DirtyFlags for the stage | the same reference counting (gxm_push.c), RT_DIRTY | none | — |
| 11 | D3DDevice_SetScreenSpaceOffset, SetTransform, SetVertexShader, SetTextureState_TexCoordIndex, the SetRenderState_* setters | They write the state (device fields / D3D__RenderState) and lazy dirty flags, which the next draw folds into the hardware (D3D_LazySetState) | stored, RT_DIRTY'd, applied at the next draw (apply_viewport uses the offset and viewport per draw) | none | — |
| 12 | D3DDevice_EndPushBuffer / RunPushBuffer / BeginPushBuffer | Begin flushes lazy state (D3D_SetStateVB) and waits; End marks state dirty (D3D__DirtyFlags) | recording with the worker drained; the replay restores live state | none found | — |

## Patches (for p1 / p2)

### P2: depth / stencil tests only with a depth surface (gxm_draw.c apply_state)
```c
static void apply_state(void)
{
    const DWORD *rs = D3D__RenderState;
    /* the XDK enables the hardware depth / stencil test only while a depth surface is bound (SetRenderTarget 305C8A /
     * 305CB1, SetRenderState_ZEnable 303B1D, _StencilEnable 303BF1): D3DRS_ZENABLE alone is not enough */
    int hasz = gxm_current_target()->depth != NULL;
    int zen = rs[RS_ZENABLE] != 0 && hasz, v = g_gs.valid;
    ...
    if (rs[RS_STENCILENABLE] && hasz) {
    ...
```
`gxm_current_target()->depth` is set by gxm_scene_ensure for the scene the draw goes into. apply_state runs after it
in draw_common and in the replay. The g_gs cache compares the resulting func / write values, so a change of target
re-applies them.

### P3: D3DDevice_Reset (gxm_d3d.c)
```c
/* XDK 305980: rebuild for the parameters, then SetRenderTarget(back buffer, depth) and Clear(ZBUFFER | STENCIL, 0, 1.0)
 * (305A03..305A1F: push 0 / 0x3F800000 / 0 / 3 / 0 / 0).  The backend keeps its one mode; the target binding is what
 * the dirty-disc screen relies on (it clears the colour itself right after, xbox_util_c2.c:266) */
int D3DDevice_Reset(void *params)
{
    PB_SYNC();
    gxm_log("D3DDevice_Reset");
    D3DDevice_SetRenderTarget(&g_back_surface, &g_depth_surface);
    D3DDevice_Clear(0, NULL, 3 /* ZBUFFER | STENCIL */, 0, 1.0f, 0);
    return 0;
}
```

### P4 (optional): Clear without a depth surface (gxm_d3d.c)
```c
void D3DDevice_Clear(int count, const void *rects, DWORD flags, DWORD color, float z, DWORD stencil)
{
    PB_SYNC();
    if (!DEVW(DEV_DEPTHSTENCIL)) { flags &= ~3u; if (!flags) return; }   /* XDK 3098F2 */
    gxm_draw_clear(flags, color, z, stencil, count > 0 ? rects : NULL, count);
}
```

### P5: SetIndices reference (gxm_push.c)
```c
void D3DDevice_SetIndices(XResource *ib, int base)
{
    PB_SYNC();
    /* XDK 306610: internal reference on the new buffer, the old one released (destroyed at zero) */
    if (ib && ib != g_indices) ib->Common += XCOMMON_INTREFCOUNT_1;
    if (g_indices && g_indices != ib) {
        g_indices->Lock = DEVW(DEV_CPUTIME); g_indices->Common -= XCOMMON_INTREFCOUNT_1;
        if (!(g_indices->Common & (XCOMMON_INTREFCOUNT_MASK | XCOMMON_REFCOUNT_MASK))) D3D_DestroyResource(g_indices);
    }
    g_indices = ib; g_index_base = base;
    ...
```

## Not side effects, but found on the way
* D3D__IndexData is the buffer's Data (a GPU address) in the XDK and a CPU address here. Both sides are consistent,
  because only the game's inline code and the backend read it. Code that passed it to the original library would
  break.
* SetScissors on the Xbox writes SURFACE_CLIP as well as WINDOW_CLIP (3067B0), so it also clips clears. The
  backend's clear honours the scissor too (gxm_draw_clear_w): consistent.
