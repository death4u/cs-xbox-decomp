# Real-data geometry fidelity sweep (p4, round 3)

Round 2's SV_HullPointContents bug belongs to a class that random-input difftests miss: float vs x87-extended
precision, and the order of a sum, in geometry code. Random planes and points almost never put a point within
rounding of a plane, but real maps do it all the time: BSP vertices lie on several planes at once, and players stand
exactly on floors. This sweep runs the geometry and physics functions original vs C, compared bit for bit, on real
map data with inputs taken from the map itself, on all 22 maps.

## Inputs (tests/test_geom_real_p4.py World)
- **Points:**
  - the BSP's vertices;
  - vertices nudged by 1 ulp, 1/32 or 1/8 along an axis;
  - points projected onto slanted node planes (within rounding), sometimes offset by +-1e-4 or +-1/32 along the
    normal;
  - entity origins with jitter, and random points in the world's bounds.
- **Rays:**
  - vertex to vertex;
  - axis-aligned rays through vertices, and 1 ulp beside them;
  - near-tangent rays: start on a slanted plane, run 16-1024 units along it, with a normal offset of 0, +-1e-4,
    +-0.01 or +-1/32;
  - player steps from origins, origin to vertex, and long random rays.
- **Boxes:**
  - the nodes' and leaves' own bounds;
  - boxes around points;
  - boxes moved so that a corner touches a real slanted plane.
- **Worlds:**
  - pmove: physents[0] is the world, then every "*N" brush entity of the entity lump (origin, angles), then player
    boxes at the spawn points;
  - server: sv.models, area nodes from the original SV_CreateAreaNode, and the same entities linked by the original
    SV_LinkEdict;
  - nav: each side loads the map's .nav with its own LoadNavigationMap;
  - studio: the map's player models, loaded by the original, with bones from the game DLL's original
    SV_StudioSetupBones on both sides.

## Results (all 22 maps, after the fixes below; `python3 tools/real_geom_table.py`)
| function | maps | cases | differ | insns/call original | C |
|---|---|---|---|---|---|
| Mod_PointInLeaf | 22 | 6600 | 0 | 256 | 293 |
| SV_HullPointContents | 22 | 6600 | 0 | 317 | 284 |
| PM_HullPointContents | 22 | 6600 | 0 | 324 | 318 |
| SV_RecursiveHullCheck | 22 | 6600 | 0 | 1458 | 1189 |
| PM_RecursiveHullCheck | 22 | 6600 | 0 | 1412 | 1060 |
| BoxOnPlaneSide | 22 | 19800 | 0 | 37 | 63 |
| R_CullBox | 22 | 13200 | 0 | 86 | 145 |
| R_LightPoint | 22 | 6600 | 0 | 2196 | 1637 |
| PM_PlayerTraceExt | 22 | 6600 | 0 | 69551 | 61548 |
| PM_PlayerTrace | 22 | 2200 | 0 | 71694 | 63806 |
| PM_PointContents | 22 | 6600 | 0 | 1439 | 1431 |
| PM_TestPlayerPositionExt | 22 | 6600 | 0 | 71034 | 58128 |
| PM_TraceLine | 22 | 2200 | 0 | 83178 | 74074 |
| SV_Move | 22 | 6600 | 0 | 3652 | 3717 |
| SV_Move_r_test | 22 | 3300 | 0 | 3612 | 3599 |
| SV_Move_r_worker_test | 22 | 3300 | 0 | 3664 | 3722 |
| PF_traceline_Shared | 22 | 3300 | 0 | 4221 | 4241 |
| SV_MoveNoEnts | 22 | 3300 | 0 | 2657 | 2483 |
| SV_TestEntityPosition | 22 | 6600 | 0 | 2429 | 2218 |
| SV_PointContents | 22 | 6600 | 0 | 602 | 513 |
| CNavAreaGrid_GetNavArea | 20 | 6000 | 0 | 467 | 668 |
| CNavAreaGrid_GetNearestNavArea | 20 | 6000 | 0 | 31747 | 38966 |
| Mod_HullForStudio (44 player models, original bone set-up) | 22 | 2640 | 0 | 113205 | 112598 |
| SV_RecursiveHullCheck through hit-box hulls (5354 of 7920 hit) | 22 | 7920 | 0 | 648 | 771 |

Counts are summed over the maps; instructions per call are averaged over the maps (test build, i386). Run:
`NAV_ONLY=query REALSWEEP_N=300 python3 tools/real_maps.py --files test_geom_real_p4.py,test_pmove_real_p4.py,test_svmove_real_p4.py,test_nav_real_p3.py`
and `REALSWEEP_N=60 python3 tools/real_maps.py --files test_studiohull_real_p4.py`. The default N is larger for a
single map run (1500 / 1200 / 300 cases).

## Bugs found and fixed (game C, kept faithful to the original)
1. **BoxOnPlaneSide (066AC0), src/common/mathlib.c.**
   - What the original does: every case of its switch sums (e1 n1 + e2 n2) + e0 n0 on the x87 stack, stores dist1 as
     a float, and compares dist2 unrounded.
   - What the C did: summed n0 first and rounded both values.
   - Effect: 122 of 4500 boxes on de_aztec (boxes touching slanted planes) came out on the wrong side. This function
     is called by R_CullBox, SV_FindTouchedLeafs (world_w1.c), the brush, alias and studio culling, and PVS checks (pr_cmds_w6.c).
   - Fixed with the corner selection by signbits. On the Vita the sums are now double; the test-build cost rose from
     46 to 63 instructions.
2. **CNavAreaGrid_GetNavArea (180B60) and CNavArea_Contains (17D210), src/dlls/bot/nav_area_c2.c.**
   - What the original does: stores GetZ's result with `fst`, but compares the unrounded st0 with the point's height.
   - What the C did: rounded it first.
   - Effect: on 7 maps' meshes (cs_militia, de_fastline, de_piranesi, de_prodigy, de_stadium, de_tides, de_vostok),
     a point within rounding of an area's height got another area, or none. This is the bots' "which area am I in".
   - The other GetZ callers either store the value (no change) or were already right.

Round 2 already fixed SV_HullPointContents the same way. PM_HullPointContents was already right.

## Round 4: the gaps closed
- **Hostage hit boxes.** The harness had faulted in the bone set-up. Hostage models keep most sequences in other
  files: cs_havana's latina.mdl has 3 sequence groups, and sequences 33-110 live in models\latina01.mdl and
  latina02.mdl, which the map archives do not carry. The game DLL's StudioGetAnim then calls the studio interface's
  LoadCacheFile, which this harness does not serve. The test now picks only the sequences whose animation is in the
  model itself (group 0), for every model.

  Results: the six cs_ maps' hostage models (latina, businessman_young, blonde, jumpsuit, businessman, schoolgirl;
  33-68 sequences, 17 boxes) give Mod_HullForStudio 40 cases each and 120 hit-box traces each, 0 differences. All
  player models still pass.
- **SV_PointContents with a contents-carrying entity.**
  - test_svmove_real_p4 now links func_water / func_illusionary entities as the game does (SOLID_NOT, skin from the
    entity lump). de_piranesi has a real func_water (skin -3).
  - Every map also gets the first brush entity's model once more as a func_water (skin CONTENTS_WATER).
  - Half the points are taken inside those entities' boxes. Most maps return CONTENTS_WATER for a fair share of
    them (up to 193 of 200; one map 0).
  - 0 differences on all 22 maps, with SV_Move, SV_Move_r, PF_traceline_Shared, SV_MoveNoEnts and
    SV_TestEntityPosition in the same world.
- **SurfaceAtPoint** joined the geometry sweep (the map's rays, sky rays, rain rays): 0 differences.

## Not covered
- **The C SV_StudioSetupBones (game DLL):** test_animation_c22 accepts it within 3e-5, because the C's acos / sin
  results are rounded to double. So the hit-box test uses the original's bones on both sides, and compares the
  engine's hulls and traces bit for bit.
- **Hostage sequences outside group 0** (round 4): their animation files are not in the map archives, so those
  sequences are not tested.
- **CNavAreaGrid_GetNearestNavArea** runs with a deterministic stand-in for the engine's trace (a floor 40 units
  below), because the c2lib harness has no server world. Its own arithmetic and the area choice are compared; the
  trace results are not real.
