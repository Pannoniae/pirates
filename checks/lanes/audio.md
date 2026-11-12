# Lane: audio (handoff)

The game's sound layer: the definition tables (CSV), the audio manager and its command queue to the audio thread,
the audio system over Miles 6.6 (`mss.h`, SDK source in `milessrc/`), sounds, streams, emitters, listener.
Units u068..u074 and u130..u134.

## u068, 2026-11-13: AudioDefines (and AudioManager)

**State:** 12 functions, all written, two files. 0 identical, 2 match, 0 inlined, 10 open (every open one read and
explained below), 0 not written.

- `src/audio/AudioDefines.cpp`: `LoadAudioDefines` (98b50), `LoadAudio2DScripts` (99810).
- `src/audio/AudioManager.cpp` (new file): 983f0..98a50, ten members of the audio manager plus `GetMovieVolume`.

### Where the unit really is

The range is two things. 98b50 and 99810 are the CSV loaders (AudioDefines.csv, Audio2DScripts.csv); they fill
`g_audioSystem`'s tables directly (free functions, not members). 983f0..98a50 are members of the **audio manager**
(`g_audioManager`, rva 4e67b0; the object every caller loads into ESI/EAX/EDI as 0x8e67b0), so they went into the new
`src/audio/AudioManager.cpp` / `.h` (please add the file to `checks/units.tsv` notes: u068's 983f0..98a50 ->
audio/AudioManager). The manager's other members are elsewhere:

- **u067's tail (97d30..983ef) is audio, not sailing/SeaLife:** 97d30 is the audio thread's Run (vtable 30ab5c, a
  `Thread` subclass, deleting dtor a12b0), 97e60 the manager's constructor, 97f10 its destructor, 97fd0 `Init`
  (frees the vectors, calls d4500, `LoadAudioDefines`, `LoadAudio2DScripts`, 9a010, 9aa50, `InitAudioSystem`,
  starts the thread, posts six 0x1e commands for 8c8270..8c8288, `ApplyFn`), 98260 the shutdown (six 0x1f
  commands). They belong in audio/AudioManager.cpp.
- u069's 9aed0 / 9af70 are `AudioManager::LoadSoundContext` / `UnloadSoundContexts` (declared in AudioManager.h;
  removed from Audio3DScripts.h). u069's 9a010 is the Audio3DScripts.csv loader, the same shape as mine: it belongs
  in AudioDefines.cpp (and 9aa50 probably too: check its file name string).
- u071: a14b0 `AudioQueue::Post`, a15a0 `AudioCommand::operator=` (compiler-generated), a0b70
  `GetSceneSoundContext`, a1230 `AudioSettings::Reset`, a1780 the audio thread's command dispatcher (switch on
  `AudioCommand::type`, 0..0x32), a16b0 its loop over the queue, a13c0 the queue statistics (remarks).

### The model (lane types, defined once)

- `audio/AudioSystem.h` (u130's header, partly written): `class AudioSystem` (vtable 312e08, 27 slots: Init 0,
  Update 4, GetTime 5, IsInitialised 6, GetListener 14, Pause 20, Resume 21, deleting dtor 26; the rest `UnkN`
  with unknown signatures), its fields at +0x548 (sound defines), +0x550 (context masks), +0x728 (2D scripts),
  +0x744 (volume channels), +0x74c..+0x76c (the name lists), the rest padding; `AudioSettings` (0x50), `VolumeChannel`
  (with the recursive inline `Chain`; the out-of-line copy is 12c150), `eVolumeChannel`, `AudioListener` (vtable
  313238, u133: SetNode slot 2, SetTransform slot 9). The lookups 129f10 / 129f60 / 12a060 are
  `AudioSystem::FindSoundType / FindSoundId / FindLoadType` (u131 range).
- **Virtual calls on the audio system go through `GetAudioSystem()`** (an inline returning a reference to
  `g_audioSystem`). The original dispatches them through the vtable at 0x8ecd78; calling them on the object
  directly makes cl devirtualise them. Fields: `g_audioSystem.m_...` directly.
- `audio/AudioQueue.h` (u071's header, partly written): `AudioCommand` (0x64: type, time, int args[8], float
  values[4], void* objects[4], NiPoint3 points[2], String text; the block grouping is what the compiler's copy
  constructor 985e0 shows), `eAudioCommand` (only the six values I could name), `AudioQueue` (100 commands, write
  index, read index; `Post`, inline `Pending`), `GetSceneSoundContext`.
- `audio/AudioManager.h`: `AudioManager` (thread, queue at +4, Mutex at +0x271c, 3D driver name, vector of loaded
  contexts at +0x2728, scene stack vector at +0x2738, pause count / flag, then unknowns to +0x275c), `eAudioScene`,
  `IsAudioAvailable()` (the "system initialised and (not quitting or g_bAudioDuringQuit)" test that Post, PushScene
  and PopScene inline). `std::vector<int>` is VC7.1's (16 bytes); a0d90 is `vector<int>::push_back`.
- `audio/AudioDefines.h`: `eSoundContext` (the 28 "In ..." columns), `SoundDefine` (0x4c), `Script2D` (0x40), counts.

### Open functions, why

- 983f0 `Set3DAudioDriver`, 984a0 `InitAudioSystem`: the original inlines `String::operator=` (its body, Assign:
  SetLength / Clear / memmove); ours calls it. 983f0 has no NULL test of the source where 984a0 has one; both written
  as `=`.
- 98570 `Pause`, 98670 `Resume`, 986e0 `AttachListener`, 987a0 `SetListenerTransform`: only `+operator_delete
  +0xfffffff8`, the destructor of the local `AudioCommand`'s empty String. The original folds the empty-buffer test
  away because its `g_emptysStr` / `g_emptyStr` are one object; ours declares two (core/String.h). For core:
  making them one object (a struct of header + chars) would remove this from every caller of `String()`.
- 98850 `PushScene`: the original inlines `GetSceneSoundContext` as a jump table (one case body per scene); ours
  calls it. Same behaviour.
- 98a50 `PopScene`: `+0xffffffff` is the `!= -1` test the original turns into the 0..15 switch.
- 98b50, 99810: loop-shape constants only (strength-reduced row offsets); `CsvTable::Get` is inlined eight times
  in the original and then called out of line (fb1f0), ours calls it everywhere. No callee or global differences.

### Header changes outside my own

AudioSystem.h, AudioQueue.h (written parts above), Audio3DScripts.h (dropped 9aed0 / 9af70), SharedSoundData.h
(dropped 129f10, 129f60, 12a060, 12c150). buildcheck: all pass. No forwarders.

### For off-limits files (after consolidation)

- core/CsvTable.h: an inline `int GetInt(int row, int column) const` (`!m_unk4 || text ? atoi(text) : 0`), written
  as `CsvTable_GetInt` in AudioDefines.h; `m_unk4` means "a missing cell reads as 0" (all three loaders pass true).
  `Get` itself was inline in the original (inlined eight times per loader, fb1f0 its out-of-line copy).
- game/GameGlobals.h: `g_duelOpponentSounds` (4c7354), `g_bAudioDuringQuit` (4cac26), declared in AudioManager.h.
- core/String.h: the single empty-string object (above).

### Engine / library code in or near the range

a0d90 `std::vector<int>::push_back`; a15a0 and 985e0 are compiler-generated (`AudioCommand` assignment / copy
constructor; I claimed 985e0 since our compile emits it out of line too).

### Bugs and oddities (none fixed)

- `PopScene` reads `m_scenes.back()` after the pop without checking that the stack is not empty.
- `GetMovieVolume` dereferences `GetChannel()` without the NULL test (fine: there are always 5 channels).
- `AttachListener` posts the node as a raw pointer and then releases its reference: the queued command holds no
  reference of its own (the dispatcher AddRefs when it runs it). Safe only while the caller keeps the node alive.
- `LoadAudioDefines` leaks the lists it allocated when a header check fails, leaving `g_audioSystem` half filled.

### Names I am unsure of

`GetMovieVolume`, the scene / context names, `AttachListener` / `SetListenerTransform` and the listener slots,
`g_bAudioDuringQuit`, `g_duelOpponentSounds`, every `m_unk*` (listed in checks/provisional_names.tsv).

### Next in this lane

Start with u071 (AudioQueue): `Post` (a14b0), the dispatcher a1780 (it will name the remaining `eAudioCommand`
values and the `args` / `values` / `objects` slots) and `GetSceneSoundContext`; then u067's tail into
AudioManager.cpp (constructor, destructor, Init, shutdown, the thread's Run) and u069 (LoadSoundContext,
UnloadSoundContexts, the Audio3DScripts loader into AudioDefines.cpp). u130's worker should replace the `UnkN`
slots of `AudioSystem` and its padding with the real members.

## u071, 2026-11-13: AudioQueue (and the rest of AudioManager)

**State:** 44 functions written (u071's 39 game functions and u067's five audio ones), three files. 0 identical,
10 match, 1 inlined, 33 open (all read and explained below), 0 not written. Library code in the range: listed below.

- `src/audio/AudioQueue.cpp` (new, claims `AudioQueue.tsv`): the remark wrapper a12f0, `AudioQueue` constructor /
  destructor / `Close` (statistics) / `Post` / `Process` (a1330..a16b0), `AudioCommand::operator=` (a15a0, the
  compiler's), `ExecuteAudioCommand` (a1780, the dispatcher).
- `src/audio/AudioManager.cpp` (claims appended to `AudioManager.tsv`): `AudioThread::Run` (97d30) and its deleting
  destructor (a12b0), the manager's constructor / destructor / `Init` / `Shutdown` (97e60..98260, u067's tail), the
  27 sound members 9eff0..a0ac0, `GetSceneSoundContext` (a0b70), `LoadDanceCues` (a0c00).
- `src/audio/AudioSystem.cpp` (new, u130's file, claims `AudioSystem.tsv`): only `AudioSettings::Reset` (a1230).

Please add to `checks/units.tsv` notes: u067's 97d30..98260 -> audio/AudioManager; u071's 9eff0..a0c00 and a12b0 ->
audio/AudioManager, a1230 -> audio/AudioSystem.

### Where the unit really is

9eff0..a0ac0 are `AudioManager` members, one per queued command: called with `queued` set they post the command
(`this` + 4 is the queue), the dispatcher calls them again with it clear and they act. Every command type is now
named after its member (`eAudioCommand`, AudioQueue.h). The handle arguments are the caller's `Sound**`: 2D ones are
checked through the sound's slot 51 (`GetScript2D`, the row at +0x5c), 3D ones through slot 60 (`GetScript3D`).
a0b70 and a0c00 are the manager's too; a1230 is the audio system's settings. a0d90..a1200 is library code.

### Open functions, why

- The 27 sound members, `Init`, `Shutdown`: only `+operator_delete / +0xfffffff8`, the destructor of the local
  command's empty String. Most likely the original drops it because LTCG sees that the out-of-line copy constructor
  (985e0) leaves the source alone, which a single TU cannot see. It is not the two empty-string objects u068
  suspected: core has made them one and the destructor is still there (u068's Pause / Resume / AttachListener /
  SetListenerTransform are open for this same reason).
- `Init` also: the two vectors are released with the swap idiom; the original inlines `vector::_Tidy` (free, zero
  the three pointers), which no public member does. Same behaviour.
- 97d30 `Run`: the original inlines `Thread::Wait` (the context mutex) and `ExitIfCurrent`; ours calls them.
- 97e60 constructor: only `-CxxThrowException +CxxThrowException` (the Mutex's `throw -1`, the import named twice).
- a12b0: the original inlines `~Thread` (`CloseHandle` of the exit semaphore); ours calls core's out-of-line one.
- a0c00 `LoadDanceCues`: on the failure path the original calls 12fb0 (`String::Free`, identical code to the
  destructor, folded), ours the out-of-line destructor 12c90.
- a15a0 `AudioCommand::operator=`: the original inlines `String::operator=` down to the resize; ours calls
  `SetLength` / `Clear`.

### Header changes outside my own

- `audio/AudioSystem.h`: `m_music` (`MusicPlayer`) at +0x518, `m_scripts3D` / `m_script3DCount` at +0x730,
  `m_startPosition` at +0x798 (the class is bigger than 0x770: 1281c0 writes +0x798, slot 9 uses +0x7d4); members
  `PlayScript2D` 1281c0, `PlaySoundFile2D` 1283d0, `PlayScript3D` 1285f0, `PlaySoundFile3D` 128a10,
  `PlaySoundGroup` 128d50, `PlayMusic` 128e70, `PlayMusicIfIdle` 128ee0, `FreeNameLists` 129b50 (FUN_ lines
  dropped); slots `Unk23(float)` / `Unk25(float)`; inline `GetSoundDefine`, `CheckAudioSystem` (the "not properly
  initialized" remark every system call inlines); `OutputSoundRemarksF3(int level, const char* format, ...)` (level
  in EAX); listener slot 7 is `SetPosition`.
- `audio/Sound.h` (u133): `Sound`, `Sound2D`, `Sound3D` (one assumed base; see provisional names), `MusicPlayer`
  (12f700 `Play`, 12faf0 `Stop`, 12fbb0 `StopSound`, 12fd80 `SetVolume`), `MusicTrack`.
- `audio/SharedSoundData.h` (u131): `SoundGroup` (12c350 `StopAll`, 12c4a0 `FadeOut`, 12c4d0 `SetVolume`); 129b50
  moved to AudioSystem.
- `audio/SoundStreams.h` (u132): 12c980 is `MakeSoundFileName(name, extension, variant)` (variant in ECX).
- `audio/Audio3DScripts.h` (u069): `Script3D` (0x58, `id`, `soundId`), `SCRIPT3D_COUNT` 244.
- `audio/AudioControl.h` (u072): `g_unkSound6` (4c8280). `audio/SoundIds.h` (u070): 9b080 is
  `AudioManager::PlaySoundByName` (declared in AudioManager.h; this on the stack, name in EDI).
- buildcheck: all pass except `platform/MovieAndGamepad.cpp` (`FUN_004d3c60` not found: its own, in progress, not
  from these headers). No forwarders.

### For off-limits files (after consolidation)

- game/GameGlobals.h: `g_menuSelectSound` (4c8270) and `g_menuUnkSound` (4c8274), declared in AudioManager.h (also
  in input/Input.h). The six session handles (4c8270..4c8288) should be `Sound2D*`, not `int`.
- town/Tavern.h: `g_bUnkAudioDisabled` (4e8eff) is `g_audioManager.m_queueDisabled`, not a global; the tavern's
  inline posts (0x22, 0x23) are `PlaySoundGroup`'s command and `AudioManager::StopSoundGroup`.
- core/CsvTable.h: an inline `CueList::Free()` (delete[] points, NULL, count 0): inlined in 97f10, 97fd0, a0c00 and
  at the top of both loaders (`FreeCues` in AudioManager.cpp for now).
- core/Thread.h: `Thread::Idle` with a time: Run waits 30 ms the way `Idle` waits 1 ms (written out in Run).
- game/CityQueries.cpp's TODO(u042) at 5fb69: the wind sound is `SeekSound2DWithPitch(true, 0x61, &handle-at-8c8240,
  offset, level)` (command 0x2e).

### Engine / library code in the range

a0d90 `std::vector<int>::push_back`, a0df0 `_Insert_n` (catch funclets a0f58, a0f64), a0f6d..a1165 its helpers
(`_Ufill`, `_Ucopy`, the throw funclets), a1170 / a1190 / a11a0 / a1200 `std::length_error` / `logic_error`
(vtable 30ab54); 1cea70 is `NiPoint3::NiPoint3()` (names row).

### Bugs and oddities

Fixed under `PIRATES_BUGFIX`:
- `PopScene` (98a50): `m_scenes.back()` after popping the last scene reads before the vector; the fix skips the
  load when the stack is empty.
- `LoadDanceCues` (a0c00): the bounds test is `script > m_script2DCount`, letting script == count read one row
  past the 2D scripts; the fix is `>=`.

Left alone: `AttachListener`, `PlaySound3D`, `PlayOrResume3D`, `PlaySoundFile3D` queue a raw node pointer without a
reference (the fix needs the dispatcher to drop one, two sites per command); `StopMusic` indexes `m_scripts2D`
unchecked; `LoadDanceCues` passes a NULL wave entry to `CompareFileTime` when the .cue exists and the .wav does not;
`SetMusicVolume` tests the handle's script and then sets the music player's volume, not the sound's; the dispatcher's
case 0xc stores `args[3]` into a dead local; `LoadAudioDefines`' leak (u068) not touched.

### Names I am unsure of

Listed in checks/provisional_names.tsv: the members after 9eff0 and their unk parameters, `m_unk274D/E`,
`m_queueDisabled`, `m_musicStartTime`, the Sound slot names, `MusicPlayer`, `SoundGroup`, the AudioSystem members
named from their callers, `g_unkSound6`, `MakeSoundFileName`.

### Next in this lane

u069 (LoadSoundContext 9aed0, UnloadSoundContexts 9af70, the Audio3DScripts loader 9a010 and 9aa50 into
AudioDefines.cpp; `Script3D`'s fields come from 9a010). Then u130 (`AudioSystem`: the members declared above, the
`UnkN` slots, the padding) and u133 / u134 (the sound classes: check the one-base assumption against the vtables
313268 / 313280 / 3133d4 first).
