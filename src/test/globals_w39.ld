/* w39: engine renderer (SCR_UpdateScreen, GL start-up, TGA / sky loading, gl_draw, particles, studio).  Every name PROVIDEd (originals as w39o_NAME in funcs_w39.ld) */
PROVIDE(scr_skiponeupdate = 0x551D58);
PROVIDE(scr_copytop = 0x6CE290);
PROVIDE(scr_preUpdateHook = 0x43EB54);
PROVIDE(scr_postUpdateHook = 0x43EB58);
PROVIDE(scr_lastUpdateTime = 0x551CC0);
PROVIDE(draw_font = 0x551960);
PROVIDE(draw_color = 0x372A08);
PROVIDE(draw_defaultColor = 0x372A14);
PROVIDE(window_rect = 0x6CE210);
PROVIDE(vid_conwidth = 0x6CE2D8);
PROVIDE(vid_conheight = 0x6CE2DC);
PROVIDE(glw_log_fp = 0x6A8E20);
