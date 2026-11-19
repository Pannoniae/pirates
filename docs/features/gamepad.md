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
  opens the map (F6) and LB the personal status page (F3); in a sea battle RB/LB are 'v'/'x'; in sneaking 'F'/'z'.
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
- D19. **A focus over the click regions for the pages only the mouse could use** (ui/RegionFocus: the career page,
  Top Ten, the Hall of Champions, the world map's panel): the d-pad and left stick (the arrows) move it to the nearest
  region that way, Enter (A) clicks the region it is on, and the page draws it as it draws the mouse's hover (its gold
  names, the map's hints). Shown while the pad is the device in use, or after an arrow until the mouse moves, so a
  keyboard player gets it too. Not a cursor: nothing moves over the screen, the focus jumps between the page's own
  targets. On Top Ten (names only) A still leaves; on the Hall it starts on Exit.
- D20. **Career page: A replays the focused entry's scene**, B leaves (the keyboard's Enter leaves while no focus is
  shown, as before).
- D21. **World map, X: the Xbox's city list** (its map had no pointer either): a dialog frame with the initials and ten
  lines, the selected one on the menus' bar. Differences from the Xbox, each because of the PC map: only the cities
  the map shows (the Xbox listed every city of the era, which would name towns the PC map hides); up and down run
  through the whole list (the Xbox stayed in one initial), left and right jump initials; the map centres the city
  right of the list and draws it hovered (the Xbox did not move the map). A shows the city close up as a click does,
  B there comes back to the list (as the Xbox), B or X closes it. The lines can be clicked.
- D22. **World map, Y: the panel's buttons** (zoom, the four scroll arrows, the four filters; the Xbox's map had no
  filters): the d-pad moves over them, the focused one gets the menus' blue bar behind it and its hint as hovered, A
  presses it (a filter toggles), B or Y goes back to the map. The d-pad now scrolls the map as the left stick does (it
  did nothing: the page reads held arrows and the d-pad sent presses); the right stick zooms (the Xbox's: up out).
- D23. **Fleet: A opens the Xbox's ship commands** (Make Flagship, Rename, Abandon; Make Flagship and Abandon greyed
  for the flagship and on a page for viewing); its Info is left out, as the PC's rows show the ship's details. The
  keyboard's Enter is still Make Flagship. Rename opens the PC's name entry, typed on the keyboard (the name-entry
  rule; the Xbox's on-screen keyboard is out of scope).
- D24. **Load and Save: Y deletes the selected save** (the Xbox's Y), the keyboard's Delete too; the PC had no way to
  delete a save in the game. It asks the Xbox's 'Are you sure you want to delete this game?' with No highlighted
  first, as a deletion cannot be undone. Both pages, from the pause menu and the main menu.
- D25. **Trade: the Xbox's keys** (106b40): LT takes the whole row, RT sells or drops it, Y sells all (merchant) or
  takes all (plunder). The pad's menu map already sent End and Page Down for the triggers, which the PC page ignored;
  the keyboard's End and Page Down now do the same. A whole row plays the coins' sound, a refused one the error sound.
- D26. **A selection from the start while the pad is in use**: the trade screen on its first good, the options, Files,
  Load and Save lists on their first line, the tavern on the first person who will talk, the land battle's Troop
  Placement on its first line, a message box with choices on its default line, else its first enabled one.
  The PC starts with none (the mouse points), so a pad's A did nothing or, in a box, answered "none" (the
  landing-party question sailed away). A box that times out keeps none: it takes its highlighted line when the time
  runs out (the resolution test would keep the new mode).
- D27. **Start opens the pause menu** in the scenes where Escape does (sailing, ship battle, duel, land battle,
  sneak), as the Xbox labelled it ("Pause/Menu") and as pads expect; the pad map's original 'P' only froze the scene,
  which left a pad no way into the menu (the menu pauses the game itself). The dance keeps Start as its pause (its
  Escape is a pause too). Decided overnight by the lead after both workers flagged it; replaces "Start stays 'P'".
- D28. **Buttons in texts: the Xbox build's own tags** (its strings read "<A> SELL ALL"): `<A> <B> <X> <Y> <LB> <RB>
  <LT> <RT> <LS> <RS> <L3> <R3> <DPAD> <DPADUP> <DPADDOWN> <DPADLEFT> <DPADRIGHT> <BACK> <START>`, the Xbox pad's
  names by position (D8), in the game's markup beside `<COLOR:...>` (ui/PadGlyphs.h). Not control characters as the
  Xbox's \x0e..\x11: those are the PC fonts' own A/B/X/Y spheres (Xbox colours on every pad), and there are 19
  buttons. MeasureText, WrapText and BuildFontText give a tag a glyph's room (1.05 line heights; the picture is 1.2,
  centred on the font's sphere, its halo over the spaces either side); DrawHudText draws the active family's picture
  over the text each frame in the text's alpha (a black shadow pass draws it black), so a family change shows at once
  without the text being rebuilt. A tag may follow another tag (the original reads one tag per character). No
  underscores in the names: the word wrap turns '_' into spaces. The widgets' texts (FxText) draw no glyphs; no
  prompt there names a key.
- D29. **Prompts follow the device in use** (UsePadPrompts: the controller on and used last), chosen when the text is
  made: a HUD line every frame, so it switches live; a message box when it opens. Pad versions: "Press <Y> to return
  to ship.", "Press <X> to attack ..." (not drawn: the next line overwrites the buffer, in the original too), the
  sneak hint "Hold down <LT> or <RT> to run.", the sneak demo's intro, the ship battle simulator's three lines, the
  resolution test's "Press <B> to reject the change.". Kept: the name entry (keyboard by rule), the Apprentice keypad
  advice (only after a mouse click), the Xbox's reconnect screen (never shown, D13). The land battle's Ctrl and Shift
  keys are hidden with the pad: it has neither.
- D30. **The pad's keypad is the same keypad with the pad's buttons**: same place, the WASD faces (no digits), the
  KEYHELP texts and the click regions as they are, and on each key where its digit was the button for that job in
  the scene's pad map (a pair for a chord: RT+A to change view, up+A to chop). A job the pad has no button for keeps
  its picture and text without a glyph (sailing's Fleet Status; the battle's three shots, which B and X cycle). A line
  above the keypad names what has no key there (the battle's "<B> <X> Shot", the land battle's "<LS> + <A> Move  <Y>
  Hold") and "<BACK> Controls".
- D31. **The controls page is on Back in every scene, closed by B** (or Back, A, Escape, Enter, a click): the Xbox's
  controller help was on Back, and no PC pad map used it. Pages: sailing, on land, ship battles, dueling, dancing,
  land battles, sneaking (the Xbox's six, plus the landing party). Opened from the input read (GetRawInput), so each
  scene has it with no change to its loop; the scene stands still meanwhile. The menus have no page and keep Back.
  Not offered to keyboard players (no pause menu or options entry): it shows the controller, and the keyboard's
  controls are on the keypad; the first pad button makes the keypad's line name Back.
- D32. **The controls page's layout**: the game's own chart (pauseMenuBG.dds, not our PNG copy, which does not ship)
  on the 4:3 interface, black beside it; the family's controller centred; a callout for each button the scene's map
  uses, from a diamond on its anchor to a label that leads with the button's glyph, a cream line over a dark one
  (readable on parchment and sea). Labels in a column either side, each as near its anchor's height as fits; buttons
  in the picture's middle (Back, Start; Minus, Plus) are labelled above it, so their lines do not cross the face
  buttons. The labels come from input/Input.cpp's maps and what each scene does with the keys, worded after the
  Xbox's CONTROLLER_* lists (ui/ControlsPage.cpp; to be kept in step with the maps). The Xbox's callout bug (two
  names that never matched its ini, so its right stick and d-pad callouts never drew) cannot recur: one table names
  the buttons and the anchor files use the glyphs' names. LB is labelled for what it does here, the Personal Status
  page (F3), not the sails D9 says.
- D33. **The art ships as TGA** (tools/assets/pad_tga.py from the PNGs, which stay the masters and do not ship): the
  engine has no PNG reader linked. The glyphs load with mipmaps and draw trilinear (they are shown at a fifth of their
  size and less).
- D34. **Headless runs can fake the family**: `pad xbox|playstation|nintendo` re-plugs the script's pad with an Xbox
  Series, DualSense or Switch Pro pad's USB ids, so SDL's type, and the glyphs and the page, follow.

## v2 (2026-11-16, after the user's first test)

The user's verdict on v1: most screens unusable with a pad, no indication anywhere of what to press, the left stick
in menus erratic ("feels like there's zero deadzone", "only registers sometimes"), the controls page art "deepfried".
The goal, agreed: **a pad player always knows where they are and what to press, the same input does the same thing
everywhere, and it feels native to the game, not an afterthought** (bindings may change).

- D35. **One menu navigation for every menu** (input/Input.cpp, GetModernMenuGamepadKey): the d-pad and the left
  stick are the same arrows with the same repeat (first repeat after 400 ms, then every 120 ms). A stick engages past
  0.3 of its travel beyond the dead zone on its stronger axis and holds until it is back under 0.1; it turns to the
  other axis only when that one clearly takes over. The cause of v1's stick: the original map fired on the dead
  zone's edge but needed half the travel to name a direction, so a slow push was swallowed, and a stick resting on
  the edge pressed again on every wobble (its channels also fell through as button codes). **Menu bindings:** A
  confirm, B back, LB / RB the pause menu's tabs (was LT / RT), LT / RT their own codes (the trade screen's whole
  row), Start back to the game from the pause menu, X / Y the screen's own actions (always in its legend), the right
  stick up / down the original's Home / Page Up (the Pedia's entries, the map's zoom).
- D36. **Back opens the map at sea** (and on land), as modern games put the map on View; RB no longer does (one
  button per action). **Start opens the pause menu in every scene, the dance included.** The controls page moves off
  Back into the options: a **Controller Layout** row, opening on the scene played last, LB / RB (or left / right)
  through every scene's page. The options' **Controller On/Off row is gone** (Config.ini's `Gamepad = 0` stays);
  Controller Layout and Vibration show only with the pads read.
- D37. **A legend bar on every screen** while the pad is the device in use (ui/PadLegend.h): "<A> Select   <B> Back"
  at the bottom right of the 4:3 interface, over the tabs in the pause menu. Each screen declares its legend with a
  PadLegendScope for as long as it runs; the innermost one is drawn by RenderFrame each frame, so nested screens and
  message boxes cover their parents' and a screen's legend changes with its state (`Set`). Wording: short verbs,
  three spaces between entries, the screen's own actions first, then the shared ones (pages, back). In the scenes
  the keypad overlay stays the legend (the user likes it); its line names what the keypad has no key for.
- D38. **Controls page art: real product photos** of the three pads, cut out, no stylisation (the user: "use a
  photo"), 2048 x 1024: Microsoft's Carbon Black render, PlayStation's DualSense render, Nintendo's Pro Controller
  front shot (the softest of the three: Nintendo's largest original is 1200 px wide). Sources and the cut-out script
  in build/gamepad_art/.
- D39. **RB at sea and on land opens the Fleet page** (F2), beside LB's Personal Status (the sailing keypad's Fleet
  Status key gets its RB glyph); **RB in a land battle is the next target** (the keyboard's Tab: the pad had no way to
  change it).
- D40. **The pad clock.** g_gamepadTimeMs gains a millisecond on every read within a tick (UpdateGamepads keeps it
  rising), and the menus read in tight loops, so it ran about five times as fast as the clock: every repeat built on
  it fired five times too fast (v1's "very sensitive"). The menu navigation's repeat is timed by GetElapsedTimeMs.
- D41. **The legend's own node** (ui/PadLegend.cpp): drawn under the frame's HUD in a node of its own, emptied each
  frame, culled while a snapshot ("SNAP" pictures behind message boxes) is taken, so a page's legend never shows
  through a box's and a screen that keeps its HUD does not keep a stale legend. The pause menu's **LB / RB glyphs sit
  at the two ends of its tab bar** (the Xbox's banner had its tab glyphs there); the pages' legends leave "pages" out.
- D42. **While the pad is the device in use** the mouse's pointer is hidden and its resting place selects nothing
  (message boxes, trade, options, lists, the sign-up, the captains' tables); mouse-only buttons that sit where the
  legend goes give way to it (the Pedia's navigation arrows, the Hall of Champions' Exit and Clear, the retirement
  screen's Exit); a real mouse move brings all of it back.
- D43. Made by the screen work (each in its file's comments):
  1. **Town menu:** the pad's B moves the highlight to the leave line instead of leaving at once (one B too many on
     the way out of a screen sailed away); A there leaves. The menu comes back on the line the pad left it by.
  2. **Pedia:** X / Y the previous / next entry (the Xbox's); an article opens with its first link selected; B in an
     article goes back to the index at its letter (the keyboard's Escape still closes the Pedia).
  3. **Options:** LT / RT flip the Challenge and Relations pages (LB / RB are the pause menu's tabs); B from a
     sub-page comes back on the row that opened it.
  4. **Sign-up sheet:** A ticks the choice under the cursor (the pad has no Space), down past the last choice
     reaches Continue.
  5. **Cutscenes and still screens** (intro shots, wedding, lost city, prison, marooning, relatives, the duel's and
     the dance's scenes, villain summaries, map pieces): the pad's A, B and Start skip or close them (ui/PadSkip.h);
     the original compared the read with Escape, Space and Enter only, so a pad could skip none, and could not leave
     the marooning at all. The legend names A.
  6. **Keypad line:** Start is "Menu" last on every scene's line; the Pause key has no glyph (the pad's pause is the
     menu); "<A> Stop" is left off on land (A only stops a walk started by a click).
  7. **Main menu:** its legend has no "<B> Back" (there is nowhere to go back to). A pad A on a box with nothing
     selected selects the default line first rather than answering blind.

Known, for the user's verdict: the Top Ten table's last row runs under the legend and the LB glyph; the pause menu's
Challenge list ("Exit Challenge Settings") and the Load list's Cancel (the original's layout) run under the tab bar.
(Fixed by D47.)

## v2 follow-ups (2026-11-17, released in 0.4.0)

- D44. **Spatial navigation on the captains' tables and in the tavern** (FindRegionToward): the pad goes to the
  nearest click region in the direction pushed, not the next in the list's order.
- D45. **The pad's keys bypass the keyboard's bindings.** The pad maps give the game's own keys; with the WASD scheme
  the pad's X (attack, 'a') had turned the ship left and the right stick's click (spyglass, 's') reefed the sails.
- D46. **The duel's chord window** (input/Input.cpp's GetDuelGamepadKey): a button and a direction make the chord in
  either order. A button with no direction held waits up to `DuelChordTime` ms (default 70) for one; a direction let
  go within that time still counts. The original took the direction held at the button's press only, so A a frame
  early was a thrust for a chop. `DuelChordTime = 0` is the original's reading.
- D47. **Nothing under the legend or the tab bar** (the bottom strip): options lists too long for the room start
  higher and close up (OptionsMenu.cpp's GetOptionListLayout, static per list because the widgets are placed once);
  Top Ten's rows close up while the legend shows; the Load page's Cancel follows the last line shown, and its slot
  lines close up in the pause menu when Cancel would reach the tabs.
- D48. **Tuning in Config.ini** (`[Modern]`, no options rows): `GamepadDeadZone` (the thumbs' inner dead zone as a
  fraction of their travel, the original's 0.375, 0 to 0.9) and `DuelChordTime` (D46, 0 to 250 ms). The menu
  navigation's hysteresis and repeat, the trigger threshold and the rumble length stay constants: feel, not hardware.
- D49 (0.4.2). **Start resumes a paused scene.** A scene paused by its Pause key (the keyboard's, or the keypad's
  Pause clicked) could not be resumed from the pad: the pad has no Pause key, and the pause menu gives the scene back
  as paused as it found it. Start in a paused scene now sends the scene's 'P' (input/Input.cpp's GetPadStartKey);
  running, it opens the menu as before.
- D50 (0.4.2). **Start opens the pause menu in towns** (input/Input.cpp's PadTownMenuScope, alive through VisitTown
  and the sneak's governor and tavern): on any town screen, Start opens the menu on its Options page, Files off,
  run inside the screen's input read as the disconnect pause is; the screen's g_pInterface is kept across it (Open
  replaces it and Close deletes the menu's). Before, a pad reached the menu in town only through Check Status.
- D51 (after 0.4.2, reverted). A Quests list as a second view of the log page (the Xbox's "<X> QUESTS", default.xbe
  `557e0`) was built (ac5aae7) and reverted: two things on one tab under one title, each row opening somewhere
  different (another tab, a full-screen summary), and a list nobody needs with the HUD's icons as the overview. The
  user's verdict, agreed: the Treasure Maps tab already shows one quest at a time; it becomes "Quests" and cycles the
  villains' summaries after the maps (D53).- D52 (after 0.4.2). **The pad's pause: d-pad left** at sea and on land (the keypad's Pause key, which shows its
  glyph; the Controller Layout page's d-pad entry). Start stays the menu in every scene (the alternative, Start as
  pause everywhere as the original PC pad map had it and Back as the menu, was weighed and not taken: Start would
  mean a different thing than the convention, and only the sea needs a bare pause). Start still resumes a paused
  scene (D49).- D53 (after 0.4.2). **The Quests tab**: the pause menu's Treasure Maps tab (named "Quests", PauseMenu.cpp's
  SetPauseMenuPageName) shows the map quests, then a page per villain quest, in the HUD panel's order; the tab's
  arrows and d-pad left / right flip through all of them (quest/TreasureMaps.cpp's modern ShowTreasureMapsPage). A
  villain's page is the summary screen in a page mode (quest/VillainQuests.cpp's ShowVillainQuestPage): its
  background (which holds the chart) stands in as the menu's backdrop, the tab bar over it, no sword, the text column
  moved right of the left arrow; the ship's caption under the chart's frame, the ship under the text column and its
  upgrades in two columns of four under the caption, clear of the tab bar and the legend (the first layout, the whole
  block under the chart, ran into the frame and the tabs with a known ship: the user's test). Feature labels in a map's
  bottom row go above their feature, clear of the search hint (the original's layout put them on it). The page shown is remembered (m_treasureMap) for the next opening. **B at sea and on land**
  opens it, or says "No current quests." when there are none; **a HUD quest icon click** opens it on that quest
  (the original opened the map or the summary as a screen of its own; taverns and governors still open the summary
  that way). Legends and the Controller Layout page say "<B> Quests"; the right stick's "Move pointer" went.- Fixed on the way (branch-only, no changelog line): the intro movies crashed with a pad in (the legend's glyphs over
  a movie frame had no render properties); the game never ended after closing the window with a pad open (SDL's event
  poll pumps the main thread's messages and dropped the WM_QUIT; GameApp::Run now ends once quitting with an empty
  queue).

## State at the end of the night (2026-11-16)

Branch `gamepad`: 2292714 (foundation, art), a0732c5 (navigation, glyphs, prompts, keypad, controls page, Start
opens the menu). Builds x64 / Win32 with 0 errors; matching gate unchanged. Every screen driven with the simulated
pad in headless runs (build/gamepad_nav_survey.md; screenshots in build/run64/pu_*.png, sv_*.png). Test package:
release/Pirates64-gamepad-test.7z (the branch's release build, SDL3.dll and the pad art included).

Not proven without a real pad: how the sticks, triggers and rumble feel; the map's city list and panel focus at real
speed; the trade screen's whole-row moves at real trigger travel; the PlayStation/Switch glyphs on real pads (the
virtual pad fakes their USB ids and SDL reports the right family).

## Morning test (the user's Xbox controller)

1. Main menu with the pad only: D-pad, A, B. New game sign-up (name by keyboard), then a town menu.
2. Town: governor, tavern, merchant (LT/RT whole row, Y sell all), shipwright, check status; Start, the pause menu's
   tabs with LT/RT/RB, B back.
3. Sailing: left stick steers, triggers zoom, Back opens the controls page (look at the art and callouts), B closes;
   X near a ship attacks; the keypad overlay shows pad buttons; touch the keyboard and it switches back.
4. Map (RB at sea): X city list, A close-up, Y panel filters, sticks pan/zoom.
5. A sea battle: steering, A fire, B/X shot type, rumble on hits; Start mid-battle opens the menu.
6. Duel, dance, land battle, sneak: each scene's Back page matches what the buttons do.
7. Fleet screen (two ships): A command list. Load/Save: Y delete.
8. Pull the USB cable mid-game: the disconnect pause; plug back, A carries on.
9. Options: Controller Off greys Vibration and the pad stops; On again.
