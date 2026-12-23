"""w51: 013520 CBasePlayerWeapon_GetWeaponPtr (return this)"""
CASES = [dict(orig=0x013520, new='CBasePlayerWeapon_GetWeaponPtr', args=lambda r, u: [r.randrange(1 << 32)], orig_regs={'ecx': 0}, ret='eax', n=20)]
