/* weapon_ptr_w51.c - a folded "return this" of the game DLL (agent w51) */

/* 013520: CBasePlayerWeapon_GetWeaponPtr (ecx = this): returns this.  The linker folded every identical function into
 * it: it is vtable slot 86 (GetWeaponPtr) of the weapons, and 0714A5 passes it as the element constructor of a vector
 * constructor iterator */
void *CBasePlayerWeapon_GetWeaponPtr(void *self)
{
    return self;
}
