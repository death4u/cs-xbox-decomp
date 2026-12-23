# Files from the user's disc that the Vita3K runs would need (p1, 2026-12-23)
Present in /home/claude/disc: FrontEnd.SXWad, CacheTree-English.SXWad, de_aztec.SXWad, Media/{CounterStrike.uix,
InGame.uix, arialuni.ttf, Sound.xsb, Wave.xwb, dlcustom.xpr}, Media/sound/* (24 .xwb + .xsb, dspimage.bin,
soundtrack), Media/Videos/{ESRB,Valve_Logo,MGS_Logo}.xmv.
The front end and de_aztec load from the SXWad archives (FrontEnd.SXWad holds media/textures/<lang>/launcher*.xpr,
loading.xpr, cstrike_common.xpr, media/Fonts/*_normal.xpr / *_IdHudFont.xpr, cstrike/resource/Loc*.txt; a map's
.SXWad holds its .xpr, _detail.xpr, loadscreens, waterplain.xpr, water/*.bum, configs).  Still needed only when the
game gets there:
- the other 27 map .SXWad files (map list / any map other than de_aztec);
- Media/Videos/AttractMovie.xmv (attract mode after idling in the menu) and Credits.xmv;
- other CacheTree-<language>.SXWad only for non-English consoles (the platform reports English);
- default.xbe / downloader.xbe / update.xbe / dashupdate.xbe: not read (only named in relaunch paths).
Not obtainable here and not from the disc: the PS Vita firmware PUP, its font package, libshacccg.suprx (see docs/v3k.md).
