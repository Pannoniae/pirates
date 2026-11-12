# Lane: core (handoff)

The game's own framework layer: strings, streams and files, text files, the text formatter, remarks (debug
logging), ini files, threads, the asset index over the FPK archives, string tables. Everything else includes it.

## 2026-11-12/13: state after waves 1 and 2, before consolidation (written by the lead from the workers' reports)

Waves 1 and 2 ran these units in parallel under rules that forbade editing shared headers, so the same types
were defined several times under different names and the tree does not compile as a whole. Each file compiled
on its own at its worker's last gate run (some only against a scratch copy of a neighbour's header). The job of
the consolidation pass is one consistent interface and a tree that compiles; nothing below is settled by
authority, only by what the instructions show.

### Units written

| unit | file | functions | state at the worker's last run |
|---|---|---|---|
| u108 | core/String | 53 of 62 written | 1 identical, 32 match, 20 open (inlining, allocator name) |
| u109 | core/TextFormat | 31 written, 4 engine templates | 1 identical, 15 match, 1 inlined, 14 open |
| u110 | core/Remarks | 45 claimed | 4 identical, 27 match, 14 open; about 12 not written (see below) |
| u111 | core/Containers | 47 of 52 | 13 identical, 17 match, 3 inlined, 18 open; 5 engine templates |
| u112 | core/VirtualStream | 44 | 2 identical, 24 match, 18 open; 3 engine templates not written |
| u107 | core/FileStream | 26 of 27 | 3 identical, 14 match, 1 inlined, 8 open; f0560 not written |
| u008 | game/ShipSpawn | 42 + 12bc0 | 9 identical, 27 match, 1 inlined, 6 open |
| u001 | game/NameTables | 6 | 2 match, 4 open until u008's names resolve |
| u015 | game/CityEconomy | 13 of 14 | 11 match, 2 open; 282e0 is NiAVObject::DetachProperty (engine) |
| u003 | town/TownGossip | 10 | 1 identical, 8 match, 1 open |
| u000 u002 u024 u042 u043 | game/SaveGame, GameState, EventLog, CityQueries, MonthlyUpdate | 42 | wave 1; now broken by the core headers' changes |

### What the code showed (the model to consolidate on)

- **String** is a template, `BasicString<T>`, with `String` (char) and `WideString` (wchar_t): a handle `m_chars`
  pointing 8 bytes past a {capacity, length} header, a shared empty buffer (`g_emptyStr` / `g_emptysStr`, one
  object). `string_vsformat` is MFC's `CString::FormatV` with `%c` counted as 1. Out-of-line members of the
  narrow class sit in u008's range under the old free names: 12df0 copy ctor (`string_setS2`), 12ec0
  `operator=(const String&)` (`string_setS`), 12f10 `operator=(const char*)` (`string_set`), 12e50
  `operator+=(const char*)` (`string_append`), 12f90 `Clear`, 12fb0 `Free` (`string_delete`), 12fe0 default ctor,
  12cb0 `String(const char*)`, 129c0 / 12a60 the two `operator+`; also 89300 `operator+=(const String&)` (u060),
  75ff0 `AppendChar` (u053), 76050 `Left(count)` (u053; result in ESI, source EDI, count ECX), f1840 `Mid`.
  core/String.h declares those members without bodies; ShipSpawn.cpp has the bodies as free functions. One of
  the two has to become the other.
- **Streams**: `FileStream` is a class (vtable 2f5864, ten slots: deleting dtor, OpenWide, Open, Close,
  GetLength, SetLength, IsOpen, Seek, Read, Write). `AssetStream : FileStream` (vtable 2f583c; reads a file or
  an entry of an FPK archive; +0x28 archive, +0x2c entry) and `TextFileStream : AssetStream` (vtable 2f5814;
  +0x30 wide flag, +0x34 String text, +0x38 WideString, +0x3c read position, +0x40 text start) are declared in
  game/ShipSpawn.h and belong in core. `VirtualStream` / `BufferedStream` are declared in core/VirtualStream.h
  and again locally in core/FileStream.cpp (delete the local copy). `TempFile : FileStream` in core/Remarks.h.
  GameTypes.h's `stream`, `stream_vtbl`, `virtualStream` structs and GameGlobals.h's `stream g_stream` are the
  old model and should go (`g_stream` is a `FileStream`).
- **One FPK directory entry, four names**: `AssetEntry` (core/VirtualStream.h, 0x28 bytes: FILETIME time, String
  name, String path, String* container, position +0x14, size +0x18, offset, nameCrc, unk24) = `ArchiveEntry`
  (game/ShipSpawn.h) = `PackFileEntry` (core/Remarks.h) = u109's. Its ctor is out of line at fbe90, its dtor fbfd0.
- **`FpkArchive`** must not derive from FileStream (its vtable in the image is FileStream's own): it holds a
  FileStream, then `AssetMap* m_entries`, a `Mutex` at +0x2c, `m_version`. Ctor / dtor fbf10 / fbec0 / fc300.
- **String table**: `StringTable` (core/VirtualStream.h, vtable 310694) = `FileArchive` (core/Remarks.h); its
  cache types are `StringTableCache` / `StringCacheSlot` = Remarks.h's `KeyedList` / `KeyedEntry`.
- **Engine templates under game names**: GameTypes.h's `struct2` is Gamebryo's `NiTArray<T*>`; `stringint_map` is
  `NiTMapBase` (16 bytes; the 17th byte belongs to `NiTStringMap`). Shared instantiations: e6420
  `NiTMapBase::RemoveAll` (was `stringint_map_clear`), 11bfc0 `GetAt` (`map_strint_lookup`), 124e90 `SetAt`,
  ed8f0 `RemoveAt`, f76e0 the NiTMap ctor, 117f90 `NiTPointerListBase::RemovePos`, fd880
  `NiTArray::AddFirstEmpty` (`struct2_4C3730`), and the NiTArray / NiTMap destructors listed in u110's and u111's
  reports (f7730, f7d60, f7750, f7780, fa470, fa4a0, f77b0, f7a30, f7b60, f7b90, fa440, f7d20, f7dc0, fbdf0,
  fbe10, fbe50, fc050, fc070, fd780, fd930). These are compiled from the engine headers, not transcribed; they
  need names rows (decorated symbol -> rva) so the gate resolves calls to them.
- **Threads** (in core/Containers, which is misnamed): `Thread` (vtable; +4 exited, +8 exit semaphore, +0x14
  state, +0x18 `Mutex* m_startAfter`, +0x1c stop requested, +0x20 stop event, +0x2c handle, +0x30 id), `Mutex`,
  `Semaphore` (= VirtualStream.h's `OwnedHandle`, vtable 710aac), `TlsSlot`. `FileCopyJob` derives from Thread.
- **Remarks**: `g_remarkWriter` (3264d4; GameGlobals.h has it as `void* OutputRemarkString`), `eRemarkLevel`
  (0 always, 1 info, 2 warning, 3 detail). Per-group wrappers elsewhere are `bool f(int level, const char*, ...)`.
- **Text formatter** (u109): `class TextFormatter` (vtable 70db70) replaces GameTypes.h's `struct1`; the instance
  stays `g_struct1` until renamed. `struct1_setF(&g_struct1, fmt, ...)` -> `g_struct1.SetText(fmt, ...)`,
  `struct1_appendF` -> `AppendText`, `struct1_vsformat` -> `FormatV(fmt, va_list, bool append)`, plus
  `LoadTokens`, `SetLanguage`, `HasStringTable`, `FindVariable`; virtuals in slot order `GetLanguageCode`,
  `OnTextFormatted`, `GetStringTableName`, `SelectDefaultLanguage`. `TextVariable {kind, String name, values}`,
  `eTextTokenKind` 0..13, `eLanguage`. Every wave-1 and wave-2 game file still calls the old free functions.
  core/TextFormat also has the window (`CreateGameWindow`, `WndProc`, `GameApp` behind `g_pApp`, declared in the
  .cpp for now) and the asset-stream members and free functions (`AssetStream::Open` f4b20, `Close` f4de0,
  `GetLength` f4e50, `OpenArchivedAsset` f4c70, `IsAssetStreamOpen` f4e60, `SeekAssetStream` f4e80,
  `ReadAssetStream` f4ea0, `AssetExists`, `ReadAssetFile`, `CopyAssetFile`, `MountAssetIndex`,
  `UnmountAssetIndex`, `UnmountAllAssetIndexes`, `FindAsset`, `FindAssetArchive`), which belong with the asset
  index. `UnmountAllAssetIndexes` (f53b0) behaves differently until `~AssetIndex() { UnmountAll(); }` and
  `~AssetMap() { Clear(true); }` exist. Engine templates in its range: f55a0, f5640, f5670 (`NiTArray::SetSize`,
  was `struct2_resize`), f5720 (`SetAt`, was `struct2_4FBA30`). Globals to add: `g_pApp`, `g_pAssetIndexes`,
  `g_pBaseAssetIndex`, `g_openAssetStreams`, `g_pStringTable`, `g_assetMutex` (Mutex at 326c18).
- **Wait cursor**: `WaitCursor` (ctor 12db0, dtor 12da0) in game/ShipSpawn.h; `g_hInstance` at 4cacd8 is really
  the wait cursor handle.

### Seams found (ranges that are not what the file name says)

- core/Containers is: threads (fa8b0..fad90), a CSV table (fadc0..fb1f0, used by audio), cue points (fb210..fb620,
  used by audio/AudioQueue), the asset index (fb640..fca80), a NiFile adaptor over the asset stream (fcaa0..fcbd0).
  Suggested: core/Thread, core/AssetIndex, and the CSV table and cue list with their callers or in a small core file.
- core/FileStream: f0280..f0d7f is a separate file, the gamepad layer (an emulation of the Xbox controller API
  over joyGetPosEx; apparently dead on PC); f0d80 on is FileStream.
- core/String: f3f40, f4010, f40c0, f40f0, f4210, f4260, f4440, f46e0, f47b0 are the application / window class
  (file association, shortcut creation, the /FXSLOAD= command line): one file with u109's f48a0 and WndProc
  f49b0 and u094's WinMain (platform/Application).
- game/ShipSpawn: 127e0..12950 and 12f70 are HUD / camera helpers plus rand1 and Sign; 129c0..13070 are String
  and stream members (above) and WaitCursor; 13080..157c0 is ship spawning.
- game/CityEconomy: 27e70..28530 scene helpers for the duel and land scenes; 28570..28fcf the economy;
  28fd0..2960b the world scene created and destroyed by WinMain.
- core/Remarks: text files f8110..f8a90, remarks f8b40..f8f10, ini files f8f50..fa610, temp file fa4d0..fa570,
  and at its start (f74e0..f80b0) TextFormatter / StringTable / cache members and engine templates.

### Not written, to redo

u110: f74e0, f7630 (TextFormatter reset / clear variables), f7bc0, f7be0, f7c50, f7cc0 (StringCacheSlot), f7e00,
f7fe0 (StringTableCache), f7ed0, f7f80 (StringTable dtor / ctor), f8060 (`CompareVariableNamesDescending`),
f80b0 (`TextVariable_AddValue`). u107: f0560 (`ShowGamepadReconnectScreen`; needs u083's HUD sprite class, vtable
6fd14c). u108: the nine application functions above. u042: the camera lines at the end of DoShipBattle and the
wind sound post in CalculateWindSpeed.

### Shared-header changes the workers asked for

GameGlobals.h: `g_cityNames[128]`, `g_playerShipNames[8]` (done); `cityStats g_cityStats[128]` (done); add
`g_landCountMap[135366]` (3b10a0), `g_nationWarshipTypes[6][5]` (3252d0), `g_traderShipTypes[32]` (322988),
`g_screenId` (3263bc), `g_screenDepth` (326a84), `g_screenStack[100]` (3268f4), `g_noticeText` (476bf8),
`g_bBattleActive` (45a118), `kTick` (45a154; a monotonic sailing tick), `g_playerGamepadPorts[2]` (4caba8),
`g_avgMajorCitySophistication` (renames `g_avgMajorCityPlayerFavor`), `g_cityRanks[2][2][2]`, `g_pCurrentFont`
(4c9de0), `WorldLabelManager` (4c9dd8, the default font), `g_pPauseMenu` (4cabe8), `g_hWaitCursor` (4cacd8,
replaces `g_hInstance`), `g_locationNames` (4db678), `g_locationNamesUsed[7]` (4ca938),
`g_nationalPirateNames[16][4]` (4cae00), and the rest in each unit's `// Not in GameGlobals.h yet (lead)` block
and `checks/names/*.tsv` data rows. `g_ssPlayerName` + `g_sPlayerName` are one `stringp`.

GameTypes.h: `stringp` is {gender, plural, String text}; `logEntry.unkId` is the time in game ticks;
`cityStats.populationLevel` is unsigned char; `playerData.specialists` unsigned; `cityLocation.pierDirection16` is
a 32-bit value; `city.field_54` + `gap56` are short[25]; `city.daughterBeauty` is a per-city seed; `ship.stock` is
7 shorts; `eGoodType` 2 / 3 (luxuries / goods) contradicts the stock field order; `UnkCameraController` (0xcc
bytes) and `OverworldCamera` are defined in three .cpp files with different fields.

Constants defined more than once: `CITY_COUNT`, `MAJOR_CITY_COUNT` (44), `FLEET_SIZE`, `TICKS_PER_MONTH` (6000),
map height 293, HUD text alignment (left / right = 2), random-below-n, screen-state push / pop, string
assign / release helpers (file statics in SaveGame, GameState, CityQueries, NameTables, CityEconomy, EventLog).

Wrong prototypes recorded as `proto` rows in `checks/names/*.tsv` and in `// Wrong in ... (lead)` blocks at the
top of the .cpp files: about 80 in all. The correct declarations there are the workers' readings of the
instructions; move each into the header that owns the function.

### Bugs found and left unfixed (waves 1 and 2 were told not to fix): candidates for PIRATES_BUGFIX

Listed in each worker's report; the mechanical ones: RemoveShipFromFleet resets wake slot 3 instead of 7;
`string_collapseRuns` misses a run one character after another; `string_shiftUp` / the .pse encryption compare a
signed char with 0xff; CsvTable::Load drops the first character of every row after the first (already fixed
under PIRATES_BUGFIX by u111); `StringTable_GetFromBlock` returns false on a cache hit; ShowTransientPopupMessage
copies 4096 bytes with an unbounded strcpy; LoadOrSaveChampions writes its ten names ten times (the file format
depends on it: leave); SpawnTradeShip and SpawnTreasureFleet write to g_ships[-1] when no slot is free; a UTF-8
byte-order mark makes a text file read as UTF-16; LoadShipNames / LoadLocationNames never test for end of file.
Left as they are by the user's decision (possibly design): monthly shop stock resetting to a third; which fleet
slots can desert; the specialist chosen by ship index.
