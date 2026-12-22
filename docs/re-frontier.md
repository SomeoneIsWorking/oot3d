# RE Frontier — the ordered RE dependency chain toward a faithful port

Tracked by `tools/re_frontier.py` (consult it FIRST; update it in the SAME commit
that changes a step). This is the fine-grained companion to `docs/codemap.md`:
the codemap says *what subsystem exists*, this says *which ordered RE step is
real reverse-engineering vs a hack that jumped ahead*.

**Hard rule (no hacks / no fallbacks):** a `⛔ hack` status is DEBT, never an
acceptable resting state. It marks a shortcut standing in for absent RE and MUST
be removed as its real mechanism lands. `re_frontier.py hacks` is the debt list;
`re_frontier.py next` tells you the next RE-ready step.

**`re-verified` MEANS FAITHFUL to the real target — not "the mechanism runs."** A
step is `re-verified` only when its OUTPUT matches the real game/binary (look /
sound / behavior) on real data. An internal trace ("bytecode reached the call
site", "N rows attached") is a mechanism check, NOT faithfulness — if it runs but
the result doesn't match the real target, it is `re-partial` with the
faithfulness gap named. The user observes the running system; that observation
overrides any internal trace.

**Fail fast & loud:** a failure must surface loudly, never silently fall back —
unless the fallback IS intended behavior of the real target being reproduced.

Statuses: ✅ re-verified · 🟡 re-partial (honest gap) · 🔬 in-progress ·
⛔ hack (debt, must remove) · ⬜ todo · ➖ skip-by-design · ✍ authored · ⏸ blocked (computed).

<!-- Entries are `## <area>` sections holding `### <id> — <title>` headings, each
     followed by `- <field>: <value>` lines. Prose ANYWHERE in this file — before,
     between or inside entries — is yours: tools/re_frontier.py edits only the
     field lines it is told to change and copies everything else through byte for
     byte, refusing the write if anything else would be lost. -->

## cutscene

### cutscene.script-format — Cutscene script container and commands
- status: re-partial
- deps: 
- evidence: docs/notes/cutscene_format.md: header and command shapes, interpreter end-frame store at 0x2C5C20 seen by watchpoint
- where: docs/cutscene.md
- gap: command payloads named only for the commands the title demo and z3d-mods use; command sizes and the text entry are in include/z3Dcutscene.hpp
- notes: 

### cutscene.interpreter — CutsceneHandler_RunScript and Cutscene_ProcessCommands
- status: re-verified
- deps: cutscene.script-format
- evidence: z3d-mods Start skip: stepping Cutscene_ProcessCommands to the end frame lands where watching lands (Kakariko intro, opening narration), save context equal but naviTimer and +0x15B4; the camera cases decompiled (point lists and 0x97's segment selection into camShot), camShot read live stepping 0 to 1 at the Kakariko intro's shot change, which z3d-mods' interpolation cuts on
- where: docs/cutscene.md
- gap: commands 0x96's entries and the spline frame counter's global (0x2C8118) unnamed
- notes: 

### cutscene.textbox — Text commands, Message_GetState and Message_CloseTextbox
- status: re-partial
- deps: cutscene.interpreter
- evidence: opening narration skip closes every box and lands in scene 81 like watching; the Deku Tree's choice (spot04 0xFFF1, text 0x1092) waits for the answer and both answers land in scene 71 like watching
- where: docs/cutscene.md
- gap: manager bytes +0xF38 and +0xFA4 are unnamed
- notes: 


## message

### message.layout — Message_LayoutText, its control codes and the text object methods
- status: re-verified
- deps: 
- evidence: z3d-mods Quick Text built on it prints every box whole (Deku Tree after Gohma, opening narration); disassembly: the parse call at 0x2E0490, the 48-entry control-code table at 0x2E058C, handlers for 0x01, 0x04, 0x05 and 0x19 calling text object methods +0x14, +0x20, +0x24, +0x8C (vtable 0x4ECCD8)
- where: docs/message.md
- gap: 
- notes: 

### message.font — the QBF1 font files and what draws their glyphs
- status: re-verified
- deps: 
- evidence: ltn16.qbf read and written back byte for byte (z3d-mods tools/z3dmods/qbf.py); the static glyph texture built from the file hashes to the texture Azahar dumps with the mode forced to 1 (B89309291EF52669, run txt-atlas1); a font drawn from an outline font prints in the Know-It-All Brothers' dialog with a texture pack's copy of that texture (runs txt-oot-r1, txt-oot-r4)
- where: docs/message.md, include/z3Dmessage.hpp
- gap: sys8.qbf's cells; the second font's small text over a word (Japanese) in the static mode
- notes: 

### message.file — the QM message file, its control codes' arguments and the prompt icons
- status: re-partial
- deps: 
- evidence: us.qm's 2510 messages read and written back byte for byte with the argument table at 0x4D6708 (z3d-mods tools/z3dmods/qm.py); message 0x1036 reworded prints with icons 0x06 to 0x09, 0x0C and 0x1C to 0x1F (run txt-oot-r4)
- where: docs/message.md
- gap: an entry's five header words; what most control codes do; the icons not seen drawn
- notes: 

## camera

### camera.fields — Camera fields the free camera reads and writes
- status: re-partial
- deps: 
- evidence: live read of play+0x364 in Kokiri Forest: play (+0xD4) is the play state, |at-eye| matches dist (+0x124), playerPosRot (+0xDC) follows Link, camDir/inputDir (+0x182/+0x17C) turn as he walks, status 7, setting 1; mode (+0x18C) reads 0 walking, 1 with L held, 6 in first person, 16 falling; Camera_Update (0x2D84C4) loads +0xD4 and checks +0x188
- where: include/z3Dcamera.hpp
- gap: camDataIdx and prevSetting only read at rest; animState and stateFlags read from Camera_Special9 only (its step to 2 placing the eye beyond a Fire Temple door, read live), behaviorFlags and the distortion fields not yet checked; Quake_Update and Camera_GetCamDataId unchecked
- notes: the OoT3D Randomizer's layout (no licence) was the starting guess; only fields seen live are named

### camera.update — Camera_Update's dispatch, call sites, View_LookAt and Camera_BGCheckInfo
- status: re-verified
- deps: camera.fields
- evidence: z3d-mods' free camera built on it orbits Link in Kokiri Forest, stays inside Dodongo's Cavern's corridor walls and hands back on L, first person, text, the Market's fixed view and cutscenes (runs oot-fc6, oot-fc8); disassembly: the three bl Camera_Update sites (0x2E2DF8, 0x2E437C, 0x2E43A0), the settings and function tables loaded at 0x2D8890/0x2D88D4, the camDir store at 0x2D93EC, Camera_BGCheckInfo's reads and writes of colChk; a write watch on the view with the Slingshot aimed in the Deku Tree shows Gameplay_Draw's second update and View_Apply (0x2E2DFC, 0x2E2E08) only while aimed, View.updateCamera (+0x1D9) set for the draw
- where: docs/camera.md
- gap: what sets View.updateCamera each tick in first person
- notes: 

### camera.settings — sCameraSettings and the function each setting and mode runs
- status: re-partial
- deps: camera.update
- evidence: table dumped from the binary (0x516FF0, 78 entries; function table 0x517260); settings read live in 14 scenes (docs/camera.md)
- where: docs/camera.md, include/z3Dcamera.hpp
- gap: settings are numbered, not named: only 0x01-0x06, 0x19, 0x1A and 0x1E are matched to their N64 names by function and scene; the horse (0x06) is read from the table, not seen live; the crawlspace (0x1E) runs Camera_Subj4, seen live in Kokiri Forest (docs/camera.md); each mode's values are not decoded
- notes: 

## items

### items.buttons — equips, the item screen's layout, ItemMenu_ApplyLayout, Hud_SetItemButton and gHud.state
- status: re-partial
- deps: 
- evidence: live: an item assigned in the item menu writes equips at 0x33C5F8/0x33C6A4 (write watch) and the button then uses it; Hud_SetItemButton's five-way switch at 0x2EFEDC; gHud.state and the three screens' state words peeked in play and under each screen; gHud.state read 11 tick by tick while View was held and 2 after (viewprobe); pad bit 12 seen in GameState.buttonsHeld (runs oot-ch2, oot-ch3); ItemMenu_ApplyLayout read from the disassembly (0x33C25C-0x33C72C) and seen rewriting equips from the layout when the screen opens (oot-ch5); Player's in-hand fields at +0x1A8 to +0x1AC watched live through items taken out and put away (ctl-held1, ctl-song11)
- where: docs/item_buttons.md, include/z3D.hpp, include/z3Dsave.hpp, include/z3Dactor.hpp
- gap: ItemMenu_ApplyLayout is not decompiled and its callers are unread; gHud's other fields and the meaning of its state beyond 0, 2 and 11 (View held) is unknown; the map screen's word was not seen up; the function that puts the in-hand item away and drops the press is not found; itemAction's other values are unnamed; unused_6C is called unused from the files read and one play session, not from every writer of the save
- notes: 

### items.ocarina — the ocarina screen's state and song list, the pad's note mapping and the song table
- status: re-partial
- deps: items.buttons
- evidence: live: the screen's state on the play page and the song list, the list's cursor and entry on show, its item table and the song table dumped, and the Song of Storms recognised from notes ORed into the pad word at PadMgr_RequestPadData + 0x98 (z3d-mods runs ctl-oca1, ctl-song2, ctl-song3); the mapping and its gate read from the disassembly (0x41A8EC-0x41A970)
- where: docs/ocarina.md, include/variables.hpp, include/z3D.hpp
- gap: the screen's object is named at four words only; the audio's matcher and its timing are read, not decompiled; warp songs and the scarecrow's song not played; the list's entry on show over a song not learned not seen
- notes: the hook site sits behind The One Screen's own hook at 0x41A904

## hud

### hud.state — what the HUD's elements read and when it shows
- status: re-partial
- deps: items.buttons
- evidence: live writes seen on both screens' HUD for health, capacity, magic, rupees, wallet, button items, ammo and the minimap switch; buttonStatus, hudVisibilityMode and doAction read in play, a text box and a cutscene (z3d-mods runs ootre-save1, ootre-state, ootre-mm-flag); Interface_ChangeAlpha, TopHud_Update, TopHud_Draw and HudItemButtons_SetIcon read from the disassembly
- where: docs/hud.md, include/z3D.hpp, include/z3Dsave.hpp
- gap: the doubled magic meter, the 500 wallet and every doAction but CHECK and NONE are not run; InterfaceContext is named at four fields only; hudVisibilityMode's other values and writers are unread; gHud.state was not re-checked under each menu
- notes: 

### hud.owners — who draws the top screen's HUD under The One Screen, and the switches
- status: re-verified
- deps: hud.state
- evidence: each switch written before the code first ran and the piece gone in the frame, text boxes still drawn (runs ootre-off-hearts, ootre-off-scenes, ootre-off-labels, ootre-off-action, ootre-off-all, ootre-off-minimap2, ootre-off-everything)
- where: docs/hud.md
- gap: 
- notes: the payload addresses hold for The One Screen 891b60e only

## save

### save.write — Sram_WriteSave and the file's layout
- status: re-partial
- deps: 
- evidence: a write watch on the checksum during the pause screen's Save lands in Sram_WriteSave (0x2FDD00, 0x2FDD24; run oot-as1); disassembly 0x2FDAC8-0x2FDE08 and its three call sites; save00.bin from a save is 0x14DC bytes equal to gSaveContext, unused_6C included (oot-sv1)
- where: docs/save.md
- gap: the callers at 0x41CACC and 0x43E120 are not identified; the queue and the second file slot are unread
- notes: 

### save.request — the queued write is the caller's to free
- status: re-partial
- deps: save.write
- evidence: disassembly of 0x2E613C, Sram_IsWriteDone (0x2FDAA4), Sram_FinishWrite (0x2FDA7C) and the pause screen's poll at 0x43A3E0; a save without Sram_FinishWrite leaves a 0x120 block holding the request and its path in the system arena (z3d-mods runs oot-k4, oot-k5); with it the arena is the same on every visit of a scene over 17 saves (oot-k6)
- where: docs/save.md, docs/notes/arena.md
- gap: the worker's queue (0x306E40, 0x31B9C0) is unread; the file loader's cache (0x4476B8, 0x447748) is unread
- notes: 

## collision

### collision.budget — what BgCheck_Allocate gives a scene
- status: re-partial
- deps: none
- evidence: disassembly of BgCheck_Allocate (0x1311D0), BgCheck_InitializeStaticLookup (0x14DA40) and StaticLookup_AddPolyToSSList (0x3562C0); the truncated list length the formula gives is the one read live (39017 in Kakariko, 23568 in Ganon's Castle, 36989 with 9333 triangles); 42355 nodes used past that length with Link standing on the last triangles over three visits (z3d-mods run oot-n1); every ROM scene's triangle and cell pairs fit its list (z3d-mods `bgcheck.py`)
- where: docs/notes/scene_collision.md, include/z3Dbgcheck.hpp
- gap: the triangle and cell test is not decompiled: z3d-mods counts the pairs that touch, 0.2% under the game's count in three scenes; the fixed-camera branch was not seen run; the moving collision's lists are unread
- notes: 

## motion

### motion.look — what the first-person look reads of the gyroscope
- status: re-partial
- deps: 
- evidence: Motion_Update, Player_UpdateLook and the SDK reader decompiled; in first person in Kokiri Forest gMotionState and focus.rot read live against a fed rate: 2.10 view degrees a degree of yaw, 1.46 of pitch; the accelerometer revise and motionOff each switched live (z3d-mods runs gyro-oot1 to gyro-oot3)
- where: docs/motion.md, include/z3D.hpp, include/z3Dactor.hpp, include/z3Dsave.hpp
- gap: aimed items not run; zero play and zero drift read in the code and seen only in MM3D's same reader; what sets bit 1 of lookFlags
- notes: 

## player

### player.push-climb — Obj_Oshihiki's push, Player_Action_PushBlock and the climbs' animations
- status: re-partial
- deps: 
- evidence: ObjOshihiki_Push, its setups and checks, Player_Action_PushBlock/PullBlock, DynaPolyActor_AddPush, Player_Action_Climb, Player_Action_ClimbOntoTop, Player_Action_HangFromLedge and Player_Action_ClimbOntoLedge decompiled; climb speed and the actions read live on the Deku Tree's first vine wall (skelAnime.playSpeed, actionFunc, Link's height a tick); z3d-mods' ObjOshihiki_Push override moves blocks with the game's pace
- where: docs/player.md, include/z3Dactor.hpp, src/game/actors/Obj_Oshihiki/z_obj_oshihiki.hpp
- gap: ObjOshihiki +0x1C0 and +0x1DC..0x1EF unnamed; the other pushable actors (Bg_Jya_Cobra, Bg_Haka) not read; BgSpot15Rrbox +0x1DC unnamed; FUN_00250AD0's use of Player_Action_ClimbOntoLedge not read
- notes: 

## file-select

### file-select.layout — file select's quads, the touch screen's projection and The One Screen's fades on the top screen
- status: re-verified
- deps: 
- evidence: quad tables at 0x5055B8 and +0x58 moved by an executable patch (BACK in the corner, fs-check); gTouchCamera2D's projection widened in Camera2D_SetMatrices only where it is the touch screen's (clip y = 1 - x / 160), into a copy: the top screen's draws pass the same camera with kept matrices (pauseframe); Presentation_DrawQueued's fade viewport (0x616CC4) grown 400 / 320 fades the whole screen (fade2, inputtest file-fade)
- where: docs/file_select.md
- gap: the fade primitive's own vertices (0x3339E8) not read
- notes: 

## pause

### pause.layout — the pause screens' state words, BACK quads and backdrop on the top screen
- status: re-verified
- deps: file-select.layout
- evidence: state words read 2 with each screen up; each screen's batch corners matched to its position table, BACK moved by an executable patch on items, gear, overworld and Deku Tree map and save (pages2, pages3); the backdrop model's transform scaled to 0.5 halved the book (bg-m0), spread to x -40 to 360 at its draw (0x6156EC); the item screen's button letters caught by a write watch on a corner (0x433A90's frame), their batch found by its corners' pointer and moved by its per-quad offsets and by its base corners (oi19, oi20); QuadBatch's offset composition read in `QuadBatch_ApplyOffsets` (0x2F9A1C); the column moved by a patch of its quad table, the buttons' icons, counts and letters moved off by their offsets after the counts' draw, the cursor held on the grid by its two wrap compares (oi28); ItemMenu_Init's quad tables and ItemMenu_Draw's layout calls read from the disassembly, layouts of the screen's kind built and drawn by the patch with the screen's sheet and a second load of message/parts.ctxb through MenuTextures_Load's calls, noCounts 1 drawing them white and 0 textured (oi40 to oi42); The One Screen's Hud_Draw drawing the ocarina's top screen copy, a layout drawn after it shown over the song list (oi40)
- where: docs/pause.md, docs/ocarina.md
- gap: the map's second layout is the Deku Tree's here, other dungeons not seen; the screens' touch hit areas not read
- notes: 

## frame

### frame.loop — one tick: logic, draw, list run
- status: re-partial
- deps: 
- evidence: Gameplay_Update (0x45238C), the frame end (0x3FD27C) and its list run (0x40C678) decompiled in Ghidra; the nngx names are the SDK's in data/oot3d.ld; Gameplay_Draw and Graph_DrawFrame (0x418B88) censused live with z3d-mods' store journal: their pages, SVCs and GSP requests, and the list buffer's writers by watchpoint; the section to the frame end call replayed at t = 1 with every request and PICA list byte-identical (180 of 180 ticks); 0x5BE20C's writers by watchpoint; the fade-in read live from PlayState.transitionCtx each tick and TransitionFade_Draw (0x45CD50) from the disassembly; Scene_Draw and AnimPlayer_Update from the disassembly, the waterfall's player watched live; ObjectKankyo's fairies read live tick by tick and their draw from the disassembly; Target_Draw (0x47B124) and its arrow turn from the disassembly, its models watched live and gameplayFrames (+0x5BF4) read stepping one a tick
- where: docs/frame.md

### frame.models — a CMB made into a model, lit, queued and freed
- status: re-grounded
- deps: frame.loop
- evidence: ZAR_GetCMBByIndex, ModelFactory_Create (0x3FF53C), the model's vtable (0x4EC018) and destructor (0x3FEFEC), Actor_Draw's and Gameplay_Draw's lighting (Room_LightAll 0x45F064, Lights_DrawRoom 0x340F44) decompiled in Ghidra; z3d-mods' lawn grass made, lit as the rooms are and drawn by the patch in Kokiri Forest, Hyrule Field and Lon Lon Ranch, its models freed and remade across scene changes (lawn15, lawnr3)
- where: docs/frame.md
- gap: the touch screen's share of the list; which thread runs FUN_00308F0C (inferred from the replay, not observed); what the 0xCC-byte pool holds
- notes: the draw section for z3d-mods' replay interpolation

## actors

### actors.chest — a chest's opening, from A to the item's text
- status: re-partial
- deps: frame.loop
- evidence: EnBox_Init (0x1899EC), EnBox_WaitOpen (0x3F0EF0) and EnBox_Open (0x3EBF3C) from the disassembly; openStep, the player's stateFlags1 and gMessageManager.boxMode read every 6 ticks through the Kokiri Sword chest's slow opening and kick (chest-obs8, chest-obs9)
- where: docs/chest.md
- gap: the player's chest action and its animations not located; the kick's choice read only from its effect
- notes: z3d-mods' chest opening skip
