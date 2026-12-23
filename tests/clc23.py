"""clc23: test helpers of the client DLL part: fake cl_enginefunc_t (gEngfuncs) and its sub-interfaces"""
from c23lib import *
import c2lib, struct
G_CL, G_TRI, G_EFX, G_EVT = 0x5430E8, 0x543230, 0x543234, 0x543238
CLF = [x.split() for x in '''SPR_Load i s|SPR_Frames i i|SPR_Height i ii|SPR_Width i ii|SPR_Set v iiii|SPR_Draw v iiip|SPR_DrawHoles v iiip|SPR_DrawAdditive v iiip|SPR_EnableScissor v iiii|SPR_DisableScissor v|SPR_GetList p so|FillRGBA v iiiiiiii|GetScreenInfo i o|SetCrosshair v iiiiiiii|RegisterVariable p ssi|GetCvarFloat f s|GetCvarString s s|AddCommand i sp|HookUserMsg i sp|ServerCmd i s
ClientCmd i s|GetPlayerInfo v io|PlaySoundByName v sf|PlaySoundByIndex v if|AngleVectors v vooo|TextMessageGet p s|DrawCharacter i iiiiii|DrawConsoleString i iis|DrawSetTextColor v fff|DrawConsoleStringLen v soo|ConsolePrint v s|CenterPrint v s|GetWindowCenterX i|GetWindowCenterY i|GetViewAngles v o|SetViewAngles v v|GetMaxClients i|Cvar_SetValue v sf|Cmd_Argc i|Cmd_Argv p i
Con_Printf v s|Con_DPrintf v s|Con_NPrintf v is|Con_NXPrintf v ps|PhysInfo_ValueForKey s s|ServerInfo_ValueForKey s s|GetClientMaxspeed f|CheckParm i so|Key_Event v ii|GetMousePosition v oo|IsNoClipping i|GetLocalPlayer p|GetViewModel p|GetEntityByIndex p i|GetClientTime f|V_CalcShake v|V_ApplyShake v ppf|PM_PointContents i vo|PM_WaterEntity i v|PM_TraceLine p vviii
CL_LoadModel p so|CL_CreateVisibleEntity i ip|GetSpritePointer p i|PlaySoundByNameAtLocation v sfv|PrecacheEvent h is|PlaybackEvent v iphfvvffiiii|WeaponAnim v ii|RandomFloat f ff|RandomLong i ii|HookEvent v sp|Con_IsVisible i|GetGameDirectory s|GetCvarPointer p s|Key_LookupBinding s s|GetLevelName s|GetScreenFade v o|SetScreenFade v p|VGui_GetPanel p|VGui_ViewportPaintBackground v p|COM_LoadFile p sio
COM_ParseFile p so|COM_FreeFile v p|- v|- v|- v|- v|- v|- v|IsSpectateOnly i'''.replace('\n', '|').split('|')]
EFX = {2: 'R_Blood v vvii', 3: 'R_BloodSprite v viiif', 4: 'R_BloodStream v vvii', 7: 'R_BubbleTrail v vvfiif', 8: 'R_BulletImpactParticles v v', 10: 'R_Explosion v viffi', 19: 'R_MuzzleFlash v vi', 27: 'R_RicochetSound v v', 30: 'R_RocketTrail v vvi', 33: 'R_SparkEffect v viii', 48: 'R_TempModel p vvvfii', 49: 'R_DefaultSprite p vif',
       50: 'R_TempSprite p vvfiiiffi', 51: 'Draw_DecalIndex i i', 52: 'Draw_DecalIndexFromName i s', 53: 'R_DecalShoot v iiivi', 60: 'R_BeamKill v i', 64: 'CL_AllocDlight p i', 65: 'CL_AllocElight p i', 66: 'CL_TempEntAlloc p vp', 67: 'CL_TempEntAllocNoModel p v', 68: 'CL_TempEntAllocHigh p vp', 69: 'CL_TentEntAllocCustom p vpip'}
EVT = dict(enumerate('- v|EV_PlaySound v ivisffii|EV_StopSound v iis|EV_FindModelIndex i s|EV_IsLocal i i|EV_LocalPlayerDucking i|EV_LocalPlayerViewheight v o|EV_LocalPlayerBounds v ioo|EV_IndexFromTrace i p|EV_GetPhysent p i|EV_SetUpPlayerPrediction v ii|EV_PushPMStates v|EV_PopPMStates v|EV_SetSolidPlayers v i|EV_SetTraceHull v i|EV_PlayerTrace v vviio|EV_WeaponAnimation v ii|EV_PrecacheEvent h is|EV_PlaybackEvent v iphfvvffiiii|EV_TraceTexture s ivv|EV_StopAllSounds v ii|EV_KillEvents v is'.split('|')))
TRI = dict(enumerate('- v|RenderMode v i|Begin v i|End v|Color4f v ffff|Color4ub v bbbb|TexCoord2f v ff|Vertex3fv v v|Vertex3f v fff|Brightness v f|CullFace v i|SpriteTexture i pi|WorldToScreen i vo|Fog v vffi|ScreenToWorld v vo|- v|- v|- v|- v|FogParams v fi'.split('|')))
def _put(e, a, tab, slot):
    """fake functions at a[slot]; remembers their addresses for clset()"""
    for i, l in tab.items():
        p = l if isinstance(l, list) else l.split()
        if p[0] == '-': continue
        n, r, at = p[0], p[1], p[2] if len(p) > 2 else ''
        f = FAKE_CL + 16 * (slot + i); e.wu(a + 4 * i, f); e.clf[n] = (f, r, at)
        d = 0
        if n == 'RandomFloat': d = lambda a: e.rs.uniform(c2lib.i2f(a[0]), c2lib.i2f(a[1]))
        if n == 'RandomLong': d = lambda a: e.rs.randint(c2lib._s(a[0]), max(c2lib._s(a[0]), c2lib._s(a[1])))
        if r == 's': d = lambda a: e.late('es', '')
        e.mc.act[f] = e._mk('cl.' + n, r, [('s', t) for t in at], 'c', None, d)
clput = _put
FAKE_CL = c2lib.FAKE + 0xB000             # slots B00-D10 of the fakes
def cl(e):
    """install the client engine tables; call first in a setup"""
    e.clf = {};
    _put(e, G_CL, dict(enumerate(CLF)), 0)
    x = e.alloc(0x130); e.wu(G_EFX, x); _put(e, x, EFX, 0x180)
    x = e.alloc(0x60); e.wu(G_EVT, x); _put(e, x, EVT, 0x180 + 80)
    x = e.alloc(0x60); e.wu(G_TRI, x); _put(e, x, TRI, 0x180 + 110); return e
def clset(e, name, ret=0, fn=None):
    """result / side effect of one client engine function"""
    f, r, at = e.clf[name]; e.mc.act[f] = e._mk('cl.' + name, r, [('s', t) for t in at], 'c', fn, ret)
def rbytes(e, a, n): e.w(a, bytes(e.r.randrange(256) for _ in range(n)))
def cent(e, i=1, **kw):
    """a cl_entity_t with random plausible contents"""
    a = e.alloc(0x730); e.randomize(a, 0x730 // 4); e.wi(a, i, 0); e.wi(a + 0x2FC, e.r.randrange(32)); return a
CUR, PRV, BAS = 0x1FE, 0x103, 8            # entity_state_t inside cl_entity_t
def cvarp(e, v): a = e.alloc(20); e.f(a + 12, v); return a
def libc(e): e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: e.alloc(a[0])); e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')])
