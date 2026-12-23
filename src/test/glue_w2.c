/* glue_w2.c: calls from the decompiled C into original functions with register arguments (test image only) */
/* Mod_HullForStudio 08B310: esi = size, stack = model, frame, sequence, angles, origin, controller, blending,
 * pNumHulls, pEdict, bSkipShield */
__asm__(".globl w2o_Mod_HullForStudio\nw2o_Mod_HullForStudio:\n"
        "push %esi\n mov 0x1c(%esp),%esi\n"
        "pushl 0x30(%esp)\n pushl 0x30(%esp)\n pushl 0x30(%esp)\n pushl 0x30(%esp)\n pushl 0x30(%esp)\n"
        "pushl 0x2c(%esp)\n pushl 0x2c(%esp)\n pushl 0x2c(%esp)\n pushl 0x2c(%esp)\n pushl 0x2c(%esp)\n"
        "mov $0x8b310,%eax\n call *%eax\n add $0x28,%esp\n pop %esi\n ret\n");
