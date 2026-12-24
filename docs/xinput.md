# XInput on the Vita: what the game relies on, and the buy button (p3, round 16)

src/platform/vita/xapi_input.c emulates Xbox controller 1 with the Vita's controls. Host test:
`tests/host/run_xinput.sh` (tests/host/test_xinput.c).

## 1. Why the buy menu did not toggle

**How the original game uses the buy button:**
* The Xbox's buy button is a click of the left stick: `bind "LBUTTON" "+buymenu"` in every *_custom.cfg on the disc.
* `+buymenu` starts a stopwatch (IN_BuyMenuDown, 18FCD0).
* `-buymenu` calls BuyMenu_ButtonUp (0E62C0). It acts only if the press lasted **0.05 to 0.5 s** and the left stick
  is not deflected (|x|, |y| ≤ 0.4).
  * With a buy menu open, it closes it (`exit`).
  * Otherwise it asks the game to open one (`canbuy`, impulse 53).
* Inside the buy menu, the same click reaches the menu through its default L3 commands `!BuyButtonDown` /
  `!BuyButtonUp` (xboxui_parse_c2.c, menu type "buymenu").
* B anywhere in a menu runs `back` (UI_ButtonsDown 0CB170), which closes the active screen (XUICmd_Back →
  UI_CloseScreen). This only happens on the **down edge** of B, `bAnalogButtons[B] > 30`, as XBInput_GetInput (0BDA30)
  and IN_Commands (19DFD0) turn it into a key event.

**What the old emulation did:**
* It reported L3 **from 0.3 s into a Circle hold until Circle was released**. A hold of 1 s gave a 0.7 s L3 press,
  which BuyMenu_ButtonUp ignores. So holding Circle toggled the buy menu only for holds of about 0.35–0.8 s, and
  neither p1's keys files nor a player hit that window.
* That covers the scripted 1-second holds: the buy menu could neither be opened nor closed by holding Circle.
* Not explained: in p1's 00:28 run the taps (`125 c`, `132 c`) should have closed the menu that the team choice
  opens. A tap gave B for 3 polls, and the test shows that already worked at 10 frames a second for a 0.15 s tap.
  Most likely the taps came before the menu opened; I could not confirm it from the logs.
* A second, real gap: presses shorter than one game frame were lost. At Vita3K's ~10 frames a second, a 30 ms tap was
  never seen.

**What it does now:**
* **Circle held for 0.3 s gives one L3 click of about 0.15 s**: down for at least one poll, then up, however long
  Circle stays held. A new click needs a new hold. So holding Circle opens the buy menu, and holding it again closes
  it, as decided.
* **A Circle tap** (released before 0.3 s) is still B for 3 polls: `+attack2` in game, `back` in menus.
* **Every controller sample since the last poll counts.** sceCtrlPeekBufferPositive is read with a 16-sample history
  (sorted by time stamp), so a press shorter than one game frame is reported once instead of being lost. If the
  history has only one sample (as it may in Vita3K), it falls back to the newest one.

**Host test** (fake 60 Hz controller with history, the game's edge / stopwatch / `back` logic modelled, at 4, 10, 30
and 60 game frames a second):
* holds of 1.0 s, 2.0 s and 0.35 s each toggle the buy menu exactly once (3 toggles, none outside 0.05–0.5 s);
* a 0.15 s Circle tap is B once and no L3, and a 30 ms tap is B and closes the menu;
* a 30 ms Cross tap is A once;
* the packet number does not move while nothing changes.

**PASS at every rate.** The old xapi_input.c fails the same test: 0 toggles, and at 10 and 4 frames a second the short
B and A taps are missed.

## 2. The XInput functions against the originals

| function (original) | what the original does / the game relies on | ours | status |
|---|---|---|---|
| XInputGetState (319670) | Copies the device's packet number (handle+8) and report. ERROR_DEVICE_NOT_CONNECTED (1167) if the device is gone, but still copies the last state. ERROR_INVALID_PARAMETER for a handle without input. The packet number changes only when a new report differs | state built from the Vita controls. The packet number now changes only when **our** state changes (compared with our own last state: XBInput_GetInput rewrites the game's copy while input is blocked) | fixed (before, the game's rewritten copy could bump it). The game does not read dwPacketNumber today |
| XGetDevices (3193A7) | Returns the device mask **and** takes those devices as known: changed := 0, last := current. XGetDeviceChanges then reports only later changes | returned 1 without marking the pad as known, so XGetDeviceChanges reported controller 1 as **inserted** at the first XBInput_UpdateDevices. That reopened it and set bInserted for a frame | **fixed** (now marks it known) |
| XGetDeviceChanges (3193C9) | inserted = current & ~last, removed = last & ~current, plus devices pulled and replugged since; then last := current | controller 1 is never removed: nothing to report after XGetDevices | ok |
| XInputGetCapabilities (319498) | Zeroes the 0x19 bytes, SubType from the device, the input masks. 1167 if the device is gone | SubType 1 (gamepad), all buttons / axes present | ok (the game only stores it) |
| XInputOpen (319436) | Opens a port's device with the polling parameters (auto-poll); ERROR_INVALID_PARAMETER for an unknown type | handle for port 0 only (one controller) | ok |
| XInputSetState (3196E3) | Rumble, asynchronous: the feedback header's status goes ERROR_IO_PENDING → ERROR_SUCCESS | completes at once (no rumble on the Vita) | ok |

### What the game reads from the state
* **Analog buttons** (A, B, X, Y, Black, White, LT, RT) count as pressed at `> 30` (XINPUT_GAMEPAD_MAX_CROSSTALK, in
  XBInput_GetInput, Input_Init and the movie skip check). Ours: 0 or 255.
* **Sticks:** `(v + 0.5) / 32767.5` with a 0.24 dead zone, rescaled (XBInput stickValue). The game's own dead zone
  hides the Vita sticks' rest jitter (about ±10 of 128, i.e. ±0.08). Ours: `(v − 128) × 256`, y inverted, so −32768
  to 32512, about 0.99 at the edge.
* **Digital buttons:** D-pad, Start, Back, L3 (the buy click), R3. Also `walkButtons` (default L3: walk at a third of
  the speed while L3 is held). Under the old mapping a long Circle hold also made the player walk slowly for its
  length; the click is now 0.15 s.
* **Unmapped by the user's decision:** R3 (`+fastlook`), White (`drop`), Black (`cycle_grenade`). The game's binds for
  them exist but nothing reports them.
* L (left trigger) is `+duck` and R (right trigger) is `+attack` in the disc's configs, as mapped.
