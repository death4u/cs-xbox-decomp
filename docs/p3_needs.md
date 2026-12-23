# p3 needs (sound, round 2)

- The built-in soundtrack: please extract `Media\sound\soundtrack\` from the disc image (all files, a directory listing
  with sizes too) into /home/claude/disc/Media/sound/soundtrack/. The game plays it as "CSX launcher track"
  (0x37B278: name, 0x37B27C: "d:\media\sound\soundtrack") through XACT's WMA stream; I need the file names and the
  codec (ASF header) to finish the WMA path. Meanwhile I test with WMAv1/v2 files made by ffmpeg.

Resolved 2026-12-23: the two files are in /home/claude/disc/Media/sound/soundtrack/ (WMAv2); nothing else needed.
