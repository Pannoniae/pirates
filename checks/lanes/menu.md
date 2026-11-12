# Lane: menu (handoff)

The front end: the new-career sign-up sheet, the opening tavern scene, and (later) the pause menu and the other
menu screens.

## u049, 2026-11-13: menu/NewGame (and the start of menu/IntroScene)

**State**: 5 functions written and claimed, none left out. 1 match (DrawSignupHint), 4 open, each only by inlining
or a lowering the compiler chose (below). 0 identical.

- 6e300 `DrawSignupSheet`: open. The name-shrinking loop has `MeasureTextScaled` (aef70) inlined in the original
  (-MeasureText, -WorldLabelManager, -g_pCurrentFont, -g_windowWidth, -0x3ff); the tick-box colour
  `colour != disabled ? white : disabled` is lowered with 0x7fc1d7e9 here and 0x803e2817 there.
- 6eb00 `ChooseSignupOptions`: open. `GetInput("Menu")` (2e440) is inlined in the original together with the
  NiTMap lookup (-sprintf, -g_inputMap1); the key test is a subtraction chain there (-0x106), compares here.
- 6edc0 `AttachCaptainCandleLights`: open on `+0xfffffff8` only: the String destructor's header pointer, `add -8`
  here and `lea [ebx-8]` there. Diff read: same calls in the same order.
- 6ee50 `LoadIntroTavernScene`: open. The original inlines `WaitCursor` (12db0 / 12da0), `SetCameraNearFar` (12840,
  with `NiCamera::SetViewFrustum` and FUN_004ad820 inside), `TurnOffWorldLights` (81100), `SceneModel::SetUnk8000`
  (c0870, the -0x8000) and, for the one quad with no path, `SceneModel::Load` (bdca0: -GetCurrentThreadId
  -FUN_004baae0 -FUN_004be3f0 -FUN_004baca0).

**Edges.** The dispatch's range 6e080..6f6cf is two things. 6e080..6edbf is the sign-up sheet: NewGame.cpp.
6edc0 / 6ee50 load the tavern scene of the opening into a struct that is a local of u050's 6fe30 (the tavern, "Take
yer pick!"): they went into **menu/IntroScene.cpp** with the struct (`IntroTavernScene`, IntroScene.h). IntroScene.h
is now partly written: its u050 prototypes are still the provisional ones, under a "Provisional:" line. Conversely,
u050's 70b90 (typing the name, calls DrawSignupSheet(true)), 71860 (the sheet's setup: "signUp_BG.dds",
"signupfont_48pt.fnt", the Continue button), 719a0 (its teardown) and 71a40 (the driver: name, then the choices, then
the start year) are the sign-up sheet's: they could go into NewGame.cpp. The u050 worker decides.

Data defined in NewGame.cpp (initialised .data of this range): `g_signupCursor` (325748, -1),
`g_signupChoicesEnabled` (32574c), the two box textures and `g_signupPortraits[5][5]` (325750..3257bb).
During the sheet `g_eraStartYear` holds the era index 0..4; 71a40 turns it into the year afterwards (3 for an
Apprentice).

**Header changes outside my own** (all provisional headers of units not in this wave):

- input/Input.h: `HitTestClickRegions` (2c6f0), `PlayMenuSound` (2e730), the click-region arrays with `kRegionY0` /
  `kRegionY1` (were DAT_), `AddClickRegion` and `FlushInput` (inline helpers the original inlines),
  `INPUT_KEY_VIRTUAL` / `INPUT_KEY_REGION`, `GetRawInput` takes `const char*`. Another worker has since reworked the
  file (GetInput, g_mouseButtons); I follow its names.
- town/TownScene.h: `DrawDialogFrame(width, height, x, y)` (881b0); FUN_004889c0 takes the sound record pointer and a
  float (the signature town/TownGossip.cpp declared locally).
- audio/AudioControl.h: `PlayUiSound` (a2380).
- render/HudDraw.h: `DrawHudText(void* font, const char* text, ...)`, `kHudQuad(NiTexture*, ...)`,
  `MeasureTextScaled(font, text)` (aef70), FUN_004af680 (a character model; takes an NiNodePtr by value and returns a
  SceneModel*), FUN_004afd20(NiAVObject*).
- ui/FFont.h: `MeasureTextHeight(text, font)` (1096b0).
- scene/TownScenery.h: FUN_004cddf0 returns `NiTexture*` and takes `int*` width / height.
- render/FAnimation.h: FUN_00505fc0 / FUN_00506040 take an `FAnimation*` and a sequence id.
- menu/PauseMenu.h: `KfmButton` (FUN_004b17f0's button; only its animation at +0x23c is known).
- render/SceneLighting.h: FUN_004ae5b0(SceneModel*, camera name).
- render/ShipModelParts.h / ShipModelSetup.h: FUN_004c1080 / FUN_004c12a0 typed; FUN_004c0870, FUN_004beee0,
  FUN_004bdca0 became SceneModel members.
- render/EffectManager.h: **`SceneModel` (vtable 6fd14c) derives from `NiRefObject`**: refcount at +4, and its inline
  constructor increments `LiveSceneObjects` (327444), which is `NiRefObject::ms_uiObjects`. Members added: the inline
  constructor (path, flags, parent, x, y, width, height, colour, texture rect) that calls `Load` (bdca0), `GetRoot`
  (baaa0), `SetUnk8000` (c0870), `SetLitNode` (beee0), the fields m_magic, m_pRoot, m_flags, m_shadowPoint,
  m_pLowDetail, m_unk64. u053 and others edited the same class at the same time; the merge is in the file.

buildcheck on all of these: a scratch file with both the old and the new call shapes compiles; every failure in the
tree's other files is the core consolidation's (stringint_map, struct1_*, AssetStream), none from these headers.

**Forwarders left** (TODO(handoff)): Input.h `FUN_0042c6f0` (town/TownGossip.cpp); HudDraw.h the old int
`DrawHudText` (game/CityEconomy, EventLog, ShipSpawn, town/TownGossip) and the old `kHudQuad` (game/EventLog);
FFont.h `FUN_005096b0` (town/TownGossip); TownScenery.h the old `FUN_004cddf0` (game/EventLog); EffectManager.h
`FUN_004baaa0(SceneModel*)` (now a forwarder to GetRoot).

**For the lead (after consolidation)**: blocks in menu/NewGame.h (g_screenId, WorldLabelManager, g_pCurrentFont,
g_pUnkMenuFont 4c9570, g_menuSelectSound 4c8270, g_menuHighlightSound 4c8278) and menu/IntroScene.h (g_screenDepth,
g_screenStack, the `PushScreenState` helper, g_pCamera, g_pUnkWorldRoot, g_pUnkSceneNode3, g_bUnkSceneLightsAttached,
g_pUnkOverlayNode 4ea008). `PushWorldLightsOff` (battle/BattleSetup.h, another worker's) leaves out the store
`g_bUnkSceneLightsAttached = 1` that both of its inlined copies (6ee50, 6fe30) and `PopWorldLights` (81180) make:
LoadIntroTavernScene makes it after the call; it belongs in the helper.

**Engine code**: cce40 (`SetViewFrustum`) is `NiCamera::SetViewFrustum` from NiCamera.inl, emitted out of line;
327444 is `NiRefObject::ms_uiObjects`.

**Bugs**: none fixed. Oddities left: Up plays the highlight sound through PlayUiSound(4), Down through
PlayMenuSound(5) (the same sound, two switch functions numbered one apart); the keys cannot reach Continue (the
cursor stops at the last era); the shipped text "consumate" is kept.

**Names unsure** (in checks/provisional_names.tsv): g_pUnkMenuFont, g_pUnkOverlayNode, SceneModel::SetUnk8000,
SceneModel::m_shadowPoint, KfmButton, IntroTavernScene::bar, PlayUiSound. The names rows for SceneModel members carry
the decorated symbol (a bare `Load` / `GetRoot` collides with other classes' members in the gate's resolver).

**Next in this lane**: u050 (menu/IntroScene): the tavern 6fe30 owns the `IntroTavernScene` local; check the struct
against its uses there (it may be longer than +0x40) and decide where 70b90 / 71860 / 719a0 / 71a40 go.

## u050, 2026-11-13: menu/IntroScene (and the rest of menu/NewGame, and sailing/SailingLoop's first function)

**State**: all 14 functions written and claimed. 0 identical; 7 match (709b0 ~IntroTavernScene, 6f860
DrawIntroTavernScene, 6fd50 HighlightIntroCaptain, 6f6d0 UnloadIntroTavernScene, 71860 BeginSignupSheet, 719a0
EndSignupSheet, 71a40 RunSignupSheet); 1 inlined (71b40 PrepareSailing: GetRoughDistanceFromComponents inlined there);
6 open, each only by inlining or a lowering the compiler chose:

- 6fa20 `PlayIntroTavernShot`: `GetHudTextHeight(NULL, NULL)` (aefd0) is inlined there, with MeasureTextHeight
  (5096b0) folded to the font's line height for NULL text (-0x3ff, -g_windowHeight3).
- 6fe30 `PlayIntroTavern`: inlined there: GetInput (2e440, -sprintf -g_inputMap1), MeasureTextScaled (aef70),
  GetHudTextHeight (aefd0), RestoreWorldLights (81180, with TurnOn/TurnOffWorldLights: -Attach/-DetachAffectedNode,
  -4c97c0/4c97c4); the key test is a subtraction chain (-0x118, compares 0x125 / 0x127 here).
- 70a80 `TrimNameToFit`: MeasureTextScaled and String::Delete (f1d50: -memmove) inlined there.
- 70b90 `EnterPlayerName`, 71120 `EnterShipName`: inlined there: GetElapsedTimeMs (2c4b0: -timeGetTime),
  GetInput, MeasureTextScaled, GetHudTextHeight, string_trimEndChar (f1b70). The name's size step is
  `y + ((~y & 1) | 2)` there, `(y | 1) + 2` here (the same values).
- 71ab0 `StartNewCareer`: the original passes PlayBikMovie a second argument, 1.0f (-0x3f800000);
  platform/MovieAndGamepad.h's PlayBikMovie takes the path only (platform lane's, in flight: not edited).

**Edges.** The range is three things. 6f6d0..709b0 is the opening's tavern (IntroScene.cpp, with 71ab0, the new
career's movies around it). 70a80..71a40 is the sign-up sheet's name typing, setup, teardown and driver, plus the
ship-naming screen (71120, called from the fleet screen 3e550) that shares the typing code and TrimNameToFit: all in
NewGame.cpp, by the address order (the original's file went 6e080..71ab0). 71b40 is the sailing loop's setup
(callers 71e00, b6070): written into a new **sailing/SailingLoop.cpp** (u051's file; added to pirates.vcxproj),
claims in checks/claims/SailingLoop.tsv. `IntroTavernScene` is 0x4c bytes: +0x40 the background (NiTexturePtr), +0x44
the animation, +0x48 its time; 709b0 is its implicit destructor. Its +0x24 model is a letterbox bar drawn top and
bottom.

**Header changes outside my own** (buildcheck run on each; the failures left are not from these: CityEconomy.cpp's
`Water::m_pLitNode`):

- ui/FFont.h: class `FFont` (0x68 bytes, constructor 108120, destructor 108190, m_unk64), `UnkFontSource` /
  `g_pUnkFontSource` (327b28), `FUN_00508670(FFont*, const char*)`; the old FUN_00508190 line removed.
- ui/FxWidgetBase.h: FUN_00508120 removed (FFont's constructor; nobody called it).
- menu/PauseMenu.h: `AddPauseMenuButton` (b17f0), `RemovePauseMenuButton` (b1940), `LoadMenuFont` (b20f0),
  `FreeMenuFonts` (b2170). Another worker added PauseMenu's fields at the same time; merged.
- render/ShipModelParts.h: `FUN_004bed70(SceneModel*, int lightSet)`, `FUN_004c1210(name, index, SceneModel* effect,
  SceneModel* model)` returning the effect instance.
- render/EffectManager.h: `SceneModel::GetAnimationDurationMs` (bc160).
- terrain/LandscapeShader.h: `FUN_004ed490(LandscapeManager*, bool)`.
- sailing/SailingLoop.h: `PrepareSailing`, two globals.
- menu/NewGame.h: g_pUnkMenuFont is gone: it is u029's `g_fonts[2]` (4c9568 + 8), loaded by LoadMenuFont.

**Forwarders** (TODO(handoff)): ShipModelParts.h `FUN_004c1210` taking `void*` effect (town/TownGossip.cpp, whose
g_fxCandleTemplate / g_fxLanternTemplate are `void*` in GameGlobals.h); IntroScene.h `FUN_00470a80` -> TrimNameToFit
(game/CityEconomy.cpp; the consolidation had added a plain declaration of it there).

**For the lead (after consolidation)**: NewGame.h's block (g_fonts[3] 4c9568 and g_pPauseMenu 4cabe8 as in
ui/StatusScreen.h; g_screenId, WorldLabelManager, g_pCurrentFont, g_menuSelectSound, g_menuHighlightSound, most now in
GameGlobals.h); IntroScene.h's block (g_pCamera, g_pUnkWorldRoot, g_pUnkSceneNode3, g_bUnkSceneLightsAttached, all in
GameGlobals.h now, and g_pUnkOverlayNode 4ea008); SailingLoop.h's block (g_unkSailingState 4ca9c0,
g_bUnkSeaSoundsStarted 4b9991). Still true: battle/BattleSetup.h's `PushWorldLightsOff` leaves out the store
`g_bUnkSceneLightsAttached = 1` that its inlined copies make (6ee50, 6fe30 write it after the call); 81180 is
`RestoreWorldLights` there (names row in checks/names/u050.tsv). The font globals are `void*` across the tree; the
sign-up font is `FFont*` because 71860 makes it with `new`.

**Engine code**: none in the range.

**Bugs**: none fixed. Oddities left: UnloadIntroTavernScene takes the fx_candle effect off the tavern but not
fx_lantern, though LoadIntroTavernScene attached both (the tavern is released right after); EnterShipName stores the
name unconditionally when the game quits (an Escape-emptied name stays empty), the player's name only when not
empty; the starting-city pick (6fe30) retries forever if every major city of the nation is CF_Invisible /
CF_UnkIgnored (it only relaxes size and wealth after 100 tries); Escape in the name screens empties the name rather
than restoring it (Enter on an empty name restores it).

**Names unsure**: in checks/provisional_names.tsv (PrepareSailing and its globals, UnkFontSource, FFont.m_unk64, the
candle effect states, FUN_004bed70's light set, PlayIntroTavernShot).

**Next in this lane**: the pause menu (menu/PauseMenu, u079: b12e0..b2810, AddPauseMenuButton & co. are typed now)
or menu/OptionsMenu (u081, which also calls PrepareSailing from b6070). The sailing lane should know SailingLoop.cpp
exists with 71b40 in it.
