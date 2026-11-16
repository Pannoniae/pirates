# Gamepad support (branch `gamepad`, 2026-11-16)

User, 2026-11-16: "Get this feature done (i.e. implement proper controller support)... it should work with other
stuff too." Proper only: no virtual cursor standing in for navigation, no text standing in for glyphs
(feedback: proper, not quick). Out of scope (user): the Xbox-only ButtonMatch boarding minigame, Xbox Live, the
on-screen keyboard (name entry assumes a keyboard once at the start).

Research: build/xbox/pad_ui_research.md (the Xbox build, decoded: the PC screens are the Xbox screens' code with 3D
buttons and kept their keyboard paths; the pad maps in src/input/Input.cpp are the Xbox's; the PC never read a pad:
the WinMM shim's status starts at JOYERR_UNPLUGGED and is never set).

## Decisions (for the user's review; each says why)

Settled with the user before starting:

- D1. **SDL3's gamepad API** (SDL3.dll beside the exe), not XInput: Xbox, PlayStation, Switch Pro and generic pads
  natively, with their layouts, hot-plug, rumble, and the pad's family for the glyphs. (User picked it.)
- D2. Work on the `gamepad` branch, pushed; main stays at 0.3.1; released together after the user's pad test.
- D3. Art may come from anywhere that fits (Xbox data, the internet), adapted to the game's look. Never the Sirona
  fonts (the button glyphs inside them are fair game, but they are 20 px: too small, so high-res art is needed).

Made during the work (the user reviews these in the morning):

- D4. **Glyphs: one painted family.** Shapes from Steam's own controller glyphs (the Steam client's
  controller_base/images/api/knockout set, SVG rendered at 512 px; covers Xbox, PlayStation, Switch), every button
  repainted in one material (warm dark iron, bevel from the upper left, cream legends with the bevel shadow of the
  letters on the game's own A/B/X/Y spheres; gold for the pressed D-pad arm and the stick-click arrow). 128 px,
  dist/pirates64_assets/pad/, made by build/gamepad_art/scripts/ (README lists sources). A first pass (Xelu's
  prompts, flat grey) was rejected by the user as "OK, but you can do better".
- D5. **Xbox A/B/X/Y as glossy domed spheres**, painted to match the game's own A/B/X/Y glyphs in its font atlas
  (colours sampled from it); PlayStation symbols in their classic colours, muted. Drawn at about 1.2x the text's line
  height (the glyphs carry a halo margin), so they sit like the font's own spheres.
- D6. **Controls page art: the makers' product photos redrawn as ink engravings on parchment** (Xbox Series,
  DualSense, Switch Pro; a plain sepia tint was tried and was muddy), with anchor files for the callouts, **over the
  PC game's own chart backdrop** (Pak3/pausemenubg.dds, the clean original of the chart the Xbox's controller page
  used). Rear buttons (triggers, shoulders) are anchored on the top edge, as a front view cannot show them. Generic
  pads use the Xbox art.
- D7. **SDL 3.4.20, checked in at third_party/SDL3** (the release's VC development package: headers, the x64 and x86
  import libraries and DLLs, the licence; no PDBs, arm64 or test library). The modern configurations link SDL3.lib and
  copy SDL3.dll beside the exe; the release ships it with its licence (pirates64_license_sdl3.txt). The matching build
  is untouched.
- D8. **The buttons by position, not by label**: SDL's south/east/west/north face buttons are the Xbox's A/B/X/Y, so
  the layout is the same on every pad (on a Switch pad the bottom button, labelled B, is the game's A). The glyphs
  have to show the pad's own label for each position.
- D9. **Black is the right shoulder button, White the left** (RB/R1/R and LB/L1/L): the Xbox S pad's two extra buttons
  sat right of the face buttons with Black outermost, and this is how Xbox emulators (xemu) map them. So at sea RB
  opens the map (F6) and LB the sails (F3); in a sea battle RB/LB are 'v'/'x'; in sneaking 'F'/'z'.
- D10. **Dead zones: the Xbox's inner 0.375 per axis kept, a 5% outer zone added, triggers from 30/255**: the pad maps
  take any non-zero stick value as a press (menus, the duel), so the large inner zone stays; the outer zone lets a
  stick whose gate stops short still reach full travel, which the helm needs for its hardest turn ((int)(x * 2)); the
  trigger threshold is XInput's, because the maps take any trigger value above 0 as held.
- D11. **Ports: the first four pads in the order they come in; every pad is player 1's**: the PC never sets
  g_playerGamepadPorts, so the game reads the sum of the ports and any pad drives it, as the original's code reads. A
  fifth pad waits for a free port.
- D12. **Steering: the WinMM joystick reads in MoveShip.cpp and BattleCannon.cpp are dropped in the modern build, not
  replaced**: the left stick already steers through GetInputAxis (its fallback is the pad's left X, the Xbox's path);
  the joystick block was dead in the original (g_joystickEnabled is only ever set to 0) and, if live, would read the
  same XInput pad a second time as WinMM's joystick 1.
- D13. **A pad pulled out while it was the device in use pauses the game with a message box** (the game's blue box
  over a still of the screen, 'The controller has been disconnected. Reconnect it to carry on with the controller, or
  carry on with the keyboard and mouse.'), closed by the pad's A once it is back (or by another pad) or by the
  keyboard and mouse. Not the Xbox's reconnect screen: it waits for a pad in a numbered port and 'Press START', which
  on a PC would lock out the keyboard; the PC's players have no ports. The box comes up at the next input read that
  has a frame to draw on (not during a movie, not before the interface exists) and gives the interrupted screen its
  text buffer and click regions back. A pad pulled out that was not in use is closed quietly.
- D14. **In the background the pads read as at rest and do not rumble**: the window's keyboard and mouse are ignored
  there too (FilterInputMessage); SDL's own background filter is off because SDL has no window to check.
- D15. **Rumble is sent for 250 ms at a time**: the battle's ramps send it every frame, so the motors stop by
  themselves when the game stops driving them (a pause, a hang). The left motor is the Xbox's heavy one (SDL's low
  frequency). Vibration = 0 sends nothing.
- D16. **Settings: [Modern] Gamepad = 1 and Vibration = 1; two rows on the options page after Controls** ('Controller:
  On/Off', 'Controller Vibration: On/Off', the second greyed with the controller off), not a sub-page for two rows.
  Turning the controller off shuts SDL down at once and lets go of whatever the pads held; on, the pads that are in
  are picked up at once.
- D17. **Device tracking**: the pad is the device in use from a button press or a stick past its dead zone; the
  keyboard and mouse from a key, a click, the wheel, or a mouse move of 8 px or more (so a jittering mouse does not
  take the prompts back). IsLastInputGamepad / GetActiveGamepadFamily in platform/Gamepad.h; the family from
  SDL_GetGamepadType: Xbox 360/One and Steam (labelled A/B/X/Y) are Xbox, PS3/4/5 PlayStation, Switch Pro, Joy-Cons
  and GameCube Nintendo, anything else generic; with no pad, Xbox.
- D18. **Headless runs drive an SDL virtual gamepad**, the only pad a /headlesstest run reads (the machine's own are
  ignored, so runs repeat), so the real path (hot-plug events, SDL's mapping, the port, the channels) is what the
  `pad` / `stick` / `trigger` actions test. The run writes what the pads do as 'headless: pad ...' lines.
