# Lane: pedia (handoff)

The Pirate-O-Pedia, the in-game encyclopedia: u087..u091 (pedia/PediaIndex, PediaNavigation, PediaText,
PediaWidgets, PediaScreen), rva c30a0..cd2ef. One object, `g_pedia` (`Pedia`, 0xe70 bytes at 4e8fe8), built by a
static initialiser and alive for the whole run. The shared types are in the lane header **`src/pedia/Pedia.h`**;
every pedia unit includes it. Layout checks: `checks/layout/Pedia.cpp` (compile it with tucheck to verify).

The text: `opedia<suffix>.txt` from lang0 (`unpacked/lang0/opedia_enu.txt`, UTF-16). `%Title` starts an article,
`;` lines are comments; a title ending in `%` is a hidden article (the port maps, the easter eggs) that the index
does not list. `%%Ports` and similar look like section headers of the index (not read yet).

## Where the lane's functions are (from the corpora, before anyone wrote u088..u091)

- u090 c9930 is **the pedia screen**: called from the pause menu (b21a0, with EBX = &g_pedia): `Open`, a loop
  while `m_bOpen` (c9a10 per frame, c5b10 when +0xdc4 is set), then a tail jump to `Close`. It tests and resets
  `m_unk7C` (0 / 1 / -1) and `m_unkDA4`. u090 is named PediaWidgets but holds the screen loop; ca490 (called by
  Open) and ca670 build the index list (+0xdbc / +0xdc0, PediaTopic nodes; FindTitle is its fallback).
- u088: c56d0 empties `m_unk90` (called by Open and Close); c4aa0 / c5030 use FindTitle; c5910..c5a60 are
  called from the input filter (u017's FilterInputMessage).
- u089: c5c50 / c5d60 fetch article text (ReadArticle, FindArticleTitle); c69f0 calls HasCursorMoved.
- u091: cad00 / cb470 draw the page (textHighlightBar.dds); cc3c0..ccb10 helpers; **ccb70..cd2a0 are mostly the
  Pedia.h types' members** (see below); cce40 `SetViewFrustum` is called from many units and is not pedia code.

## u087 pedia/PediaIndex, 2026-11-13

State: 11 pedia functions written plus 9 template / type members that sit in u091's range (claimed here because
they compile from Pedia.h in this TU). Gate: 4 identical, 7 match, 3 inlined, 6 open, 0 not written of those 20.
Not written: c30a0, c3150, c31a0, c31e0 (not pedia; below).

Open, all inlining of String members (the original inlined `operator=`, `Mid`, the `String(const char*)` ctor,
`SetLength` and `TextFile_ReadLineNarrow`, which we call):
- c3940 GetPediaFileName: `*path = "opedia" + suffix + ".txt"`; the assignment is inlined in the original.
- c3a50 LoadTitles, c3eb0 ReadArticle: ReadLineNarrow (f8460) and string_setWide / Mid / Assign inlined there.
- c42e0 FindArticleTitle, c4560 FindTitle: Assign / copy constructor / SetLength inlined (c42e0 inlines even
  SetLength's reallocation check: the -0xffffffe0 constant).
- c3790 Open: a -8 immediate (our String destructor's `add eax, -8` against their `lea`); otherwise the same.
- c3890 Close: `+?g_mouseButtons` only: u017's new name for 46c360 has no names row yet (FlushInput, Input.h).

Real edges: the pedia starts at c3280. c30a0, c3150 / c31a0 and c31e0 are other subsystems; not written:
- c3150 / c31a0: constructor and deleting destructor of a 12-byte NiRefObject-derived class (vtable 30d02c)
  holding a heap copy of a name; c30a0 removes an element from an `NiTArray<T*>*` at owner+0x20 (find by value,
  then RemoveAtAndFill). Callers are u083 / u084 (ship model set-up, the class at u084's bdfc0 / bdb30); they
  belong in render/ShipModelSetup (u084), whose worker should write them with the owner's type.
- c31e0: called once by the world set-up (28fd0) after Init: lays out a 4 x 10 grid from the window size
  (rows (i+5)*h/12 into 4c95a0[4], columns (i+2)*w/14 into 4c95b0[10]) and copies the player's name into 4c9578
  with its length in 4cac10. Looks like the gamepad name-entry keyboard; its file is not known. game/CityEconomy.cpp
  calls it as FUN_004c31e0 (local declaration).

Header changes outside my own (all provisional headers, rebuilt with buildcheck; the failures it reports are the
core consolidation's, not these):
- pedia/PediaScreen.h: dropped the FUN_ declarations of ccb70..ccd60, cd100, cd170, cd250, cd2a0 (now members
  of the Pedia.h types; ccb70 / ccbb0 / ccbf0 are engine NiTMapBase / NiTMap template code); ccfd0 is
  `String operator+(const String&, char)` and `string_setFromChar` is `String* (String*, char)` (both String
  members that belong in core/String.h).
- pedia/PediaNavigation.h `FUN_004c56d0(Pedia*)`, pedia/PediaWidgets.h `FUN_004ca490(Pedia*)` (EDI / stack).
- scene/TownScenery.h: ce080 is `String GetLanguageFileSuffix(TextFormatter*)` ("_" + language code, upper case;
  a TextFormatter member, belongs in core/TextFormat.h).
- ui/FxWidgets.h: 502460 is the constructor of `FxWidgetLibrary` (4 bytes: an FxWidgetManager*; registers the
  Fx* NiStream loaders); `g_pFxWidgetLibrary` (4cac40) declared there.

For off-limits files (after consolidation): `extern PauseMenu* g_pPauseMenu; // 4cabe8` is in pedia/PediaIndex.h
for game/GameGlobals.h. game/CityEconomy.cpp declares `g_unkPediaIndex` (now `g_pedia`, a `Pedia`) and
`FUN_004c3690(void*)` (now `g_pedia.Init()`) locally; it should include pedia/PediaIndex.h and call those.

Forwarders: pedia/PediaIndex.h `FUN_004c3a50(void*)` -> `Pedia::LoadTitles` (u017's GetRawInput reloads the pedia
on a debug key); scene/TownScenery.h `FUN_004ce080(void*, void**)` -> `GetLanguageFileSuffix`
(game/NameTables.cpp).

Engine / library code met (names rows in checks/names/u087.tsv): `NiTArray<String>` ~ 5a050, SetSize b0b90,
SetAt b0df0, RemoveAll b9650; `NiTMapBase<.., String*, int>` RemoveAll e6420, GetAt 11bfc0, SetAt 124e90 (code
shared with the other 4-byte maps); NiTMapBase / NiTMap deleting destructors ccb70 / ccbb0 and NiTMap::NewItem
ccbf0 in u091's range. The engine's added scene-object virtual (db0a0) is not called or overridden here.

Bugs: none fixed. Oddity left alone: ReadArticle's position is uninitialised when neither "title%" nor "title" is
in the map (it then seeks to whatever was on the stack); every caller seen passes titles from the file.

Names I am unsure of (checks/provisional_names.tsv): StringKeyMap, PediaPicture, Pedia::m_letter,
m_lastCursorX / Y, FxWidgetLibrary. Most Pedia fields are still `m_unkXXX` by offset; the next units name them.

Next worker in the lane: read `src/pedia/Pedia.h` first and extend it (rename the m_unk fields as your code shows
them; PediaUnkSlot, PediaUnkDF0 and the NiObjectPtr members' real types are open). u090's c9930 is the screen's
entry and the best place to learn the fields. u091's worker: cd170 `PediaPicture::Reset` is declared and yours to
write; do not re-claim the Pedia.h template members listed in checks/claims/PediaIndex.tsv.

## u090 pedia/PediaPages (was planned as PediaWidgets), 2026-11-13

The range holds no widgets: it is the pedia's pages. c9930 `Pedia::Run` (the screen loop), the index page (c9a10
RunIndex, c9b00 OpenIndex, c9bc0 CloseIndex, c9c20 LayOutIndex, ca490 SortTopics, ca670 BuildIndexPage) and the
article page's layout, which u089's article code calls (c7fd0 GetScrollLine, c8070 SetUpPictureCamera, c82b0 /
c8440 Add / RemoveScrollbar, c84b0 PlacePicture, c8580 AddNavigationButtons, c8a10 RemoveNavigationButtons, c8aa0
LayOutText, c8fc0 ReadPicture + c9560 / c9670 helpers, c9770 RemoveTags). So the file is `src/pedia/PediaPages`;
`pedia/PediaWidgets.h` is deleted. **checks/units.tsv still says pedia/PediaWidgets for u090: lead, please change
it to pedia/PediaPages.** The unit's edges are the plan's (c7fd0..ca670); all 19 are Pedia code.

State: 19 written, 0 identical, 7 match, 0 inlined, 12 open, 0 not written.
Open, each only inlining (the original inlines what we call, or the reverse) and the String members:
- c8580 AddNavigationButtons: `AddClickRegion` (input/Input.h's inline) is called, not inlined, by our compile.
- c82b0 AddScrollbar: `FxScrollbar::SetStepCount` is `__forceinline` in ui/FxWidgets.h; the original calls it out
  of line (103730). u114's worker: consider plain `inline` (u029's StatusScreen uses it too).
- c8aa0 LayOutText, c9c20 LayOutIndex, c9b00 OpenIndex: MeasureTextScaled (aef70), GetHudTextHeight (aefd0),
  AddClickRegionSized and the String members (Assign, Mid, Clear, copy constructor) inlined in the original.
- c8fc0 ReadPicture: GetElapsedTimeMs (input/Input.h; the timeGetTime function-local static) inlined there.
- c9930 Run: the String copy constructor (the article title passed by value) inlined there.
- c9a10 RunIndex: GetInput("Menu") inlined there (sprintf "%s_%03X" and the g_inputMap1 lookup).
- c9670 ReadPediaNumber, c9770 RemoveTags, ca490 SortTopics (also IsListedTitle inlined), ca670 BuildIndexPage:
  String members only.

What the code showed (all in Pedia.h; layout checks extended in checks/layout/Pedia.cpp):
- +0x7c is the page to open next (`ePediaPage`: 0 index, 1 article, -1 none); +0xda4 / +0xdc4 are the index /
  article loops' flags; +0x80 (`m_currentTopic`, was m_letter) is where the index page starts (a letter, or a title
  with the titles after it) and the title the article loop is given.
- +0x90 is the history ring (200 `PediaLink` {String, int}, PushHistory c5770), +0x6d0 / +0x6d4 / +0x6d8 its
  position / first / last; +0x6e4 / +0x6e8 the page's links: link i is click region i, after the five navigation
  regions (`ePediaRegion`, PEDIA_FIRST_LINK = 5; pause menu buttons 15..19, `ePediaButton`).
- +0xdb4..+0xdc0: the sorted listed titles (SortTopics, at Open) and the index page's list (BuildIndexPage).
- +0xdcc the article's wrapped lines, +0xde4 their count, +0xde8 the line height (a float).
- +0x78 the picture camera (GameCamera), +0xd30 the article's FxScrollbar, +0xd34 the picture's SceneModel, +0xd38
  the picture kind (`ePediaPictureKind`: 1 .nif / .kfm, 2 .dds). PediaPicture's fields are named from ReadPicture:
  an article's first line "#file, n, n, ..." gives a texture's source rectangle, or a model's size, three unk14
  numbers, scale, angles (degrees) and animation.

Header changes outside my own (buildcheck run on each; all pass except platform/MovieAndGamepad.cpp's undeclared
FUN_004d3c60, which is that in-progress file's own):
- pedia/Pedia.h: the fields above, Pedia members for u088 / u089 (PushHistory, RunArticle), PediaUnkSlot ->
  `PediaLink` with an inline `Set` (that is u091's ccf00: claim it from there).
- pedia/PediaIndex.cpp (written, free): the renamed fields, `SortTopics()` for FUN_004ca490, and
  `g_struct1.GetLanguageFileSuffix()` (scene/TownScenery.h's forwarder no longer has a pedia caller).
- pedia/PediaNavigation.h: c58c0 is `bool IsListedTitle(String)`; c5770 is Pedia::PushHistory.
- pedia/PediaText.h: c5b10 is Pedia::RunArticle(String). pedia/PediaScreen.h: cad00 (Pedia*, input), cb470 /
  ccab0 (Pedia*), ccda0 is `String operator+(char, const String&)`; dropped ccf00 (PediaLink::Set) and cce40
  `SetViewFrustum` (NiCamera::SetViewFrustum, engine, out of line).
- menu/PauseMenu.h: PauseMenu's buttons (+0x18 `m_buttons[43]`, smart pointers to the KfmButton/FxButton objects;
  +0xc4 `m_buttonShown[43]`) and `HidePauseMenuButton` (inline; the first half of RemovePauseMenuButton b1940).
  KfmButton is the FxButton (0x294 bytes, vtable 7116a0) that AddPauseMenuButton news.
- ui/FxWidgets.h: `FxWidgetManager::DetachWidget` (104160: RemoveWidget, then the parent's DetachChild).
- render/SceneLighting.h: ae390 is `PushCamera(NiCameraPtr)`. render/Renderer.h: `GameCamera` (ff360 is its
  constructor, 0x238 bytes) and FUN_004ff6b0(NiCamera*, float) as game/CityEconomy declares it.

After consolidation (block in pedia/PediaPages.h): `g_uiCameraDistance` 326384 (640), `g_pRenderer` 4ea08c,
`g_pInterfaceRoot` 4ea008, `g_fonts` 4c9568. SetUpPictureCamera gives the camera GameGlobals' `g_pUnkWaterArg`
(4e9fe8), which render/Wake.h calls `g_spSceneRoot` (a NiNodePtr): one name for GameGlobals. The two pedia globals
g_pediaSavedCameraFar / Near (4c95d8 / 4c95dc) are defined in PediaPages.cpp; u089's c5fa0 reads them back.

Engine code: none in the range. Called: NiCamera::SetViewFrustum (cce40), NiNode::AttachChild / DetachChild,
NiAVObject::GetObjectByName (virtual; slots not checked against classes.tsv, the gate drops vtable references). The
added scene-object virtual (db0a0) is not called or overridden.

Bugs: none fixed. Oddities left alone: LayOutText never ends on a word wider than a whole line (542 units): the
word is retried on each new, empty line; ReadPicture looks for the end of the file name from the start of the text,
not from the '#'; OpenIndex sets m_bOpen (+0), not the index flag, which Run has set already.

Names I am unsure of: in checks/provisional_names.tsv (m_articleTitle, PediaLink, PediaPicture::rootPosition,
GameCamera, g_uiCameraDistance, PlacePicture); m_lastCursorX's row is struck (RunIndex stores the cursor there).

Next in the lane: u089 PediaText (c5b10 RunArticle mirrors RunIndex and calls the layout functions above; c5fa0
restores the camera planes) or u088 PediaNavigation (PushHistory and the history fields are already in Pedia.h).
