# Saving

USA `code.bin`. Read from the disassembly and live memory (z3d-mods harness).

## Sram_WriteSave (0x2FDAC8)
`Sram_WriteSave(GameState* state, s32 fileSelect)` is the one routine that writes the file. Its
three callers: the pause screen's Save (0x43A344, `fileSelect` 0), 0x41CACC (`fileSelect` 0) and
a tail call at 0x43E120 (`fileSelect` 1).

With `fileSelect` 0 and the state a play state (the byte at `GameState +0x100` is 3) it:
- sets `gSaveContext.sceneIndex` to `play->sceneNum`,
- copies the scene's chest, switch, clear and collect flags into `gSaveContext.sceneFlags`
  (`Play_SaveSceneFlags`, 0x2E62DC),
- adds one to `gSaveContext.saveCount`.

Then, for either argument, it stamps the date (save +0x13BC..+0x13CC), zeroes the checksum at
+0x14D8, sums the first 0x14DC bytes with `Save_Checksum` (0x2FAF90) and stores the result there, copies those bytes
into the file's buffer and queues the write.

The queued write is a request object: `Sram_WriteSave` allocates 0x118 bytes from the system
arena (0x2E613C: `+0x00` result, `+0x04` size, `+0x08` done flag, `+0x0C` kind 4, `+0x10` buffer,
`+0x14` the path `data:/save00.bin` as UTF-16) and keeps the pointer at 0x50BB58. The write
itself runs on another thread (0x42C964: open, set size, write, `CommitSaveData`, then sleep so
the whole takes at least a second).

The caller owns the request. All three callers poll `Sram_IsWriteDone` (0x2FDAA4: 1 when
nothing is pending or the pending request's done flag is set) every frame and then call
`Sram_FinishWrite` (0x2FDA7C: waits for the request, frees it with `SystemArena_Free` and
clears 0x50BB58). `Sram_WriteSave` does not look at 0x50BB58: called again without
`Sram_FinishWrite` it overwrites the pointer and the earlier request stays allocated. Each
such block sits at the top of the scene's allocations and splits the arena's free space
(z3d-mods runs oot-k4, oot-k5: one 0x120 block per save, the request with its path inside).

`save00.bin` is those 0x14DC bytes as they are: `gSaveContext` from its start, checksum last. A
file saved with bytes in `unused_6C` keeps them (read back from the file: z3d-mods run oot-sv1).

Called from play with `fileSelect` 0, outside the pause screen, it writes a file that loads after
a restart (z3d-mods' autosave: runs oot-as2, oot-as3).

## Loading a file
`FileSelect_ReadSlots` (0x447150, called at 0x42FAE8 as file select opens) reads the three files
of the quest into `gSaveSlots` (0x55BEC0, 0x15C4 bytes each; the master quest's follow the
others), sets `gSaveSlotsUsed` (0x55BEA8, a word each) for those that are there and right, and
returns once all are read. It takes no arguments and needs nothing of file select.

File select's load (0x44735C, `FileSelect_LoadSlot`) copies the slot's buffer, 0x14DC bytes, into `gSaveContext`
(`__aeabi_memcpy4`), checks the sum and tail-branches (0x4474F4) to `FileSelect_LoadGame`
(0x449DEC). That calls `Sram_OpenSave` (0x44FBD4, its only caller: 0x449E04) and then sets
`gameMode` 0, the next state `Gameplay_Init` (0x4352F0, 0x8038 bytes), `respawnFlag` 0 and
`respawn[RESPAWN_MODE_DOWN].entranceIndex` -1, clears the timers and the HUD's state, and returns
at `FILE_SELECT_LOAD_GAME_RETURN` (+0x114, `pop {r4-r6, pc}`).

`Sram_OpenSave` is the N64's restart rule on `sceneIndex` (+0x7E, the scene `Sram_WriteSave`
stored): the dungeons, `SCENE_YDAN` to `SCENE_GANONTIKA`, through a table at 0x44FEC4 of their
entrances; a boss room (`SCENE_YDAN_BOSS` to `SCENE_HAKADAN_BS`) to its dungeon's entrance
(Gohma's to 0, King Dodongo's to 4, Barinade's to 0x28, ...); `SCENE_GANON_SONOGO`,
`SCENE_GANONTIKA_SONOGO`, `SCENE_GANON_BOSS`, `SCENE_GANON_FINAL` and `SCENE_GANON_DEMO` to
Ganon's castle's; any other scene to Link's house (0xBB) for the child (and from Link's house for
either age) or the Temple of Time for the adult. Nothing in the file says where in the scene Link
stood.

## Respawn points
`Gameplay_SetupRespawnPoint(play, mode, playerParams)` (0x36C494) fills `respawn[mode]` from
play: the entrance from `gSaveContext.entranceIndex`, the room from `roomCtx.curRoomNum`
(play +0x4C30), the player's `world.pos` and `shape.rot.y`, the params, and the temporary switch
and collectible flags (play +0x222C, +0x2248). It sets nothing in `SCENE_YOUSEI_IZUMI_TATE` (0x3C)
and `SCENE_KAKUSIANA` (0x3E). Its callers with `RESPAWN_MODE_DOWN` pass
`RESPAWN_PLAYER_PARAMS_DOWN` (0xDFF; 0x132C40, 0x192394, 0x10D1DC, ...); a grotto's entrance passes
`RESPAWN_MODE_RETURN` with 0xCFF (0x33432C).

`respawnFlag` above 0 starts the next play at `respawn[respawnFlag - 1]`:
- `Player_Init` (0x191844) copies that point's `pos` into `world`, `home` and `prevPos`, its
  `yaw` into `shape.rot.y`, its `playerParams` into `params` and its temporary flags into play;
- the first room's load (0x44F36C) takes that point's `roomIndex` instead of the entrance's;
- other readers (0x1CE8A4, 0x239AD8, 0x239B88, 0x44F0C4) return or skip their work while it is
  above 0, the same for every mode; 0x44E0B4 alone tells 1 and -1 apart.

With 1 or -1 (`RESPAWN_FLAG_DOWN`, a void out) `Player_Init` also sets Player +0x249E (the N64's
`unk_A86`) to -2; it counts up each update (0x250AD0) and 0x132AD0 then calls
`Player_InflictDamage(play, -0x10)`: a void out's lost heart. Seen: a file loaded with
`respawnFlag` 1 started Link at the point with a heart less, health 0x30 to 0x20 (z3d-mods run oot-rs2).
With 2 (`RESPAWN_FLAG_RETURN`, a grotto's exit) none of that is set, and `Player_Init` skips its
own `Gameplay_SetupRespawnPoint(play, RESPAWN_MODE_DOWN, 0xDFF)` and the return point's params.

## Unused bytes
`unused_EA4` (+0xEA4, `SAVE_UNUSED_EA4_SIZE` 0x10 bytes, after `fw`: the N64's `unk_E8C`) is in
the saved block and nothing in the code reads or writes it on its own:
- no instruction addresses it: a scan of every literal-pool load of an address in
  `gSaveContext` (from the base, +0x1000 and +0x1400 alike) followed through adds and offsets,
  and the Ghidra decompilation of all 9734 functions with each `DAT_` resolved, find no access
  in +0xEA4..+0xEB3 (they do find every `sceneIndex` access: `Sram_WriteSave`, 0x41CAB8,
  `Sram_OpenSave`);
- the whole-block operations cover it: a new file zeroes +0x30..+0x14DC (0x2E244C,
  `__rt_memclr_w`), `Sram_WriteSave` sums 0x14DC bytes from the start and copies them to the
  slot's buffer, the load copies them back;
- a write watch on it from boot through loading a file, play in Kokiri Forest, the save prompt's
  Save, Quit and loading again sees only the load's copy (called at 0x447390) and
  `Sram_InitDebugSave` (0x449A18, back at the title), never a write in play or by
  `Sram_WriteSave` (z3d-mods run oot-rs6, with the patch's use of it off); the player's file has
  zeros there after four saves.

## Resume where you saved (z3d-mods)
z3d-mods keeps a resume point there (patch/oot3d/resume_point.cpp): written at `Sram_WriteSave`'s
entry from play, applied at `FileSelect_LoadGame`'s return by setting `entranceIndex`, the down
and return points and `respawnFlag` `RESPAWN_FLAG_RETURN`. Seen: Kokiri Forest (oot-rs3) and the
Deku Tree's room 5 (oot-rs5) resume at the saved place, room and `shape.rot.y`, after Quit and
after a restart from a state taken before the game read its files, health kept; a void out there
returns Link to the same place with the usual heart lost (oot-rs3); a save in Gohma's room loads
at the Deku Tree's entrance, the game's rule (oot-rs7).
`unk_13D0` is not unused: +0x13D0, +0x13D4 and +0x13D8 (`lookInvertY`, docs/motion.md) are read and written (0x10B6F4, 0x138EF8,
0x3F4BEC, 0x45CB94, ...).

A play state's end sets the file's age from `PlayState.linkAgeOnLoad`. The title's play state is an adult's, so a file
loaded over the title by hand needs that field set to the file's own age first, or a child's file goes on as an adult's
(seen live in zelda3d-revamped).
