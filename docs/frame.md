# The frame

How one 30 Hz tick runs, from the disassembly of the USA build (Ghidra on `code.bin`).

- `Gameplay_Update` (0x45238C) runs `Play_Update` (0x2E2E60), the tick's logic, then
  `Gameplay_Draw` (0x2E25F0), which records the tick's draws; `Graph_DrawFrame` after it turns
  them into the PICA command list. The draw also runs the
  active camera's update once more when `PlayState + 0x361` is set (`camera.md`).
- The frame end, 0x3FD27C, is `Graph_DrawFrame`'s last call, virtual (`blx r3` at +0xD40,
  0x4198C8, `GRAPH_DRAW_FRAME_END_CALL`): binds the next display buffers (`nngxActiveDisplay`
  0x311EE0 and `nngxBindDisplaybuffer` 0x311C70, top screen 0x400 and bottom), waits vsyncs
  (`nngxWaitVSync` 0x3101DC) until the vsync count reaches the tick's target, then 0x40C678 runs
  the bound command list (`nngxRunCmdlist` 0x311954) and binds the other of two
  (`nngxBindCmdlist` 0x3120D4): the command lists are double-buffered, the index at the pair's +0.
- `Graph_ThreadEntry` (0x416208) is the game thread's loop. Each pass runs the game state
  (`Gameplay_Update` among them, through the state's function pointer), `Motion_Update`
  (0x416368), then `Graph_DrawFrame` (0x418B88) at +0x190 (0x416398), and 0x31BEBC, 0x31BD30
  and 0x31BB84.
- A tick's frame shows late: its display transfer lands in the back display buffer at the frame
  end, and the swap that shows it comes after the next tick's draw section. The vsync wait is a
  LightEvent at 0x5B5118 (wait 0x30B304) that the vblank handler signals until the counters at
  nngx state +0x154/+0x158 change.

## Requests

A `GxRequest` is nngx's own record, not a GSP command: its first byte is the kind (the GSP
command id it becomes), byte 2 set stops the run after it, and six words follow. The frame end's
dispatcher, 0x3027DC (from `nngxRunCmdlist`), turns each into GSP commands as follows (`r1` to
`r6` the words):

- 0, DMA: source `r1`, destination `r2`, size `r3`.
- 1, command list: address `r1`, size `r2`; bit 0 of `r3` is the GSP command's flag, and unless
  bit 2 of `r3` is set a cache flush of the list (GSP command 5) goes first.
- 2, memory fill: per buffer a start (`r1`, `r4`), a value (`r2`, `r5`) and a size word (`r3`,
  `r6`): the byte count in bits 0 to 22 (the end is start plus count) and the fill width in bits
  23 and 24 (the GSP control is `(word >> 15 & 0x300) | 1`). A start of 0 is no buffer.
- 3, display transfer: input `r1`, output `r2`, the input and output sizes `r3` and `r4` as the
  GSP takes them (width low, height high), and `r5` in nngx's flag bits: bit 6 the flip, bits 0-2
  the input format, 3-5 the output format, 7-8 the scaling, 9 the 32-pixel blocks, 10 linear input,
  11 no swizzle. The GSP's crop bit (2) is set when the output is narrower or shorter than the
  input.
- 4, texture copy: input `r1`, output `r2`, size `r3`; `r4` and `r5` hold the input's and output's
  width and gap with their halves the other way round from the GSP's; the GSP flags are 8, with 4
  when either gap word's low half is nonzero.

## What the draw section touches

Measured in z3d-mods with the core's store journal around the call (USA build, Kokiri Forest,
`interp census`; Azahar `core/section_replay`), per tick:

- `Gameplay_Draw` (from `Gameplay_Update` +0xA8, `GAMEPLAY_UPDATE_DRAW_CALL`) makes no SVC and
  touches no GSP or hardware register. It runs about 99k instructions and stores to about 65
  pages: .data/.bss (0x500000-0x5FFFFF, ~10), the heap's 0x81xxxxx pool (~33) and 0x80/0x82/0x87,
  0x98 pages, its stack, and the linear heap's 0x140000xx command-list objects. It does not write
  the PICA list: it fills the game's own draw records, which the list build turns into PICA
  commands.
- Run twice from the same start state, it stores the same bytes: with the first run's stores
  rolled back, a second run left every page it wrote equal to the first in 178 of 180 ticks. The
  two others differed in the word at 0x5BE20C.
- 0x5BE20C is the free-list head of a pool of 0xCC-byte objects (0x15A13xxx in this run).
  FUN_00407A9C takes one (FUN_00309E5C on the pool at its `this` +8) and FUN_00407ACC gives one
  back (FUN_00309250). The give-back also runs from FUN_00308F0C (the virtual call at 0x308F68,
  through FUN_00407840, vtable entry 0x4EC974), which walks 16 slots and returns the finished
  ones. A replay runs no other thread, so a give-back between the section's start and end
  (FUN_00308F0C's thread is inferred, not observed) leaves the real run's head different from the
  replay's; the replay's own output does not change (watch on 0x5BE20C; in a
  6 s walk the page differed in 22 of 180 replays, every PICA list byte-identical).
- `Graph_DrawFrame` (0x418B88) writes the command list: the current list's buffer (0x14193880
  in this run, 0x180000 bytes, 0x8E30 used) is stored to by FUN_003FB5EC, FUN_00466E0C and
  nngxSplitDrawCmdlist (0x302A1C, from FUN_00300328) and nothing in `Gameplay_Draw`. It also runs
  the HUD (`Hud_Update` 0x41E944, `TopHud_Update` 0x41DECC). It reaches the device: per tick six
  `SendSyncRequest` to `gsp::Gpu` with header 0x000C0000 (TriggerCmdReqQueue, at 0x4A0810), each
  after an `ArbitrateAddress` at 0x30E280, and two more `ArbitrateAddress` at 0x30B394. The six
  match the list object's six requests: four command lists and two display transfers (top and
  bottom screen).
- The nngx command-list object (`GxCmdlist` in include/z3D.hpp, two of them at 0x14000020 and
  0x1400006C, the bound one at `gNngxState.boundCmdlist`) holds the tick's requests (`GxRequest`,
  "Requests" above: here 1 run a command list and 3 display transfer). Up to the frame end call
  they are all in it, four command lists and the two screens' display transfers; the frame end
  hands them to the GSP. From `Gameplay_Update` +0xA8
  to that call the section makes no SVC but ArbitrateAddress signals (0x30E280 on 0x5B5098,
  four a tick), and a run from the same start state leaves the same requests and PICA lists byte
  for byte.
- Other writers store while the section runs (the window is preempted): heap pages 0x15325000-
  0x15330000 and 0x15A08000-0x15A39000, DSP memory 0x1FF52000-0x1FF77000 and the shared page
  0x1FF82000. A replay neither needs nor touches them.
- Not yet traced: the touch screen's share of the list and where the bottom-screen HUD records
  are drawn.

## Actors in the draw

- `Gameplay_Draw` calls `Actor_DrawAll` (0x4618E4) with the play state and its `actorCtx`. It
  walks the 12 actor lists (`ACTORCAT_MAX`, `Actor.next`), projects each actor's `world.pos`,
  and calls `Actor_Draw` (0x2D5F68) for those with a draw function and flag 0x40 or 0x20 set.
- `Actor_Draw` builds `Actor.modelMtx` at draw time (0x3679D0): translation `world.pos`, with
  `shape.yOffset * scale.y` added to y (and the play state's offset at +0x414 when flag 0x1000
  is set), rotation `shape.rot`, then `scale`. It then calls the actor's draw function. So an
  actor's root follows `world.pos` and `shape.rot` as they stand when the draw runs.
- Skeletons pose in the update, not the draw: `SkelAnime_Update` (0x36B4EC) advances `curFrame`
  and FUN_002BB34C evaluates the animation into `jointTable` (FUN_002BD9EC) and blends the
  morph (FUN_002C3814). `SkelAnime_DrawOpa` (0x35E240) only queues the skeleton's model
  (`SkelAnime.model`) in a deferred list (FUN_004C7AB0, called at +0x70,
  `SKELANIME_DRAW_OPA_QUEUE_CALL`, with the `SkelAnime` in r1) with its matrix and limb
  callbacks; it is the only caller.
- The joint table holds `limbCount` `SkelJoint`s (0x34 bytes): each limb's 3x4 matrix relative
  to its parent, rotation rows from the animation's Euler angles and the translation last, as
  FUN_002BD9EC writes them. Link's `SkelAnime` sits at +0x254 in the player actor, 25 limbs, its
  joint table inline after it.
- The player's red damage flash is stepped in the draw: `Player_Draw` (0x4BF618), while
  `Player.invincibilityTimer` (+0x2488, counted down a tick by the update, 0x250B50) is above 0,
  adds 50 less the timer, clamped to 8 to 40, to `Player.damageFlashTurn` (+0x227B, a byte) and
  sets the model's red fog from it. Watched in Hyrule Field by the Stalchildren (z3d-mods `field`
  state): the timer 12, 11, 10 ... and the turn 0x20, 0x48, 0x70, 0x98, written at 0x4BF6CC.

## Models

How an actor's CMB becomes a drawn model, from `Bg_Spot01_Idomizu` (Kakariko's well water) and
the functions it calls.

- `FUN_00372f38(actor, play, &model, cmbIndex, ..., 0)` takes the ZAR of the actor's object
  (`actor + 0x1E`, its bank, in `play->objectCtx`) and, for each pair, the CMB manager
  `ZAR_GetCMBByIndex` (0x358EF8) gives, then `ModelFactory_Create` (0x3FF53C, the factory's
  vtable entry 2) on it. It sets the factory's context word (+8) to `actor + 0x178` around the
  calls. `FUN_00350F34` frees them: it lowers a live-model count `FUN_00372f38` raised and calls
  each model's vtable entry 1 (0x3FEFC0), which destroys the model's parts and frees it. The lights
  context goes with it only when the model owns one (`shared` 0, kept at +0x1C); a shared one stays.
- `ZAR_GetCMBByIndex` makes a manager once per CMB and keeps it in the ZAR: `CMB_MANAGER_SIZE`
  bytes from `gResourceAllocator`, `CMBManager_Init` (0x320458) with the CMB's data, its owner
  word (+0x38) set to `gModelSystem + 0x168`, then `CMBManager_Upload` (0x31FF64, second argument 1),
  which allocates the GPU copies of the CMB's vertices, indices and textures. The CMB data stays
  the manager's. The vertex arrays' GPU address is kept at `CMB_MANAGER_VERTICES` (+0x2C): in
  Kokiri Forest a model of the manager drew its positions from that address (0x1F147D28, physical
  0x18147D28).
- `ModelFactory_Create(factory, manager, shared)` builds the model (0xB0 bytes) and its parts.
  With `shared` 0 it makes the model a light context (0x234 bytes) of its own; with 1 it uses the
  factory's context word, the actor's.
- Each frame an actor's draw sets the model's world matrix (`FUN_003721E0`: a MTX34 copied to
  `MODEL_MATRIX`) and queues it (`FUN_00372170`), which adds it to the queue at
  `gModelSystem + 0x180` (`ModelQueue_Add`, 0x330B98; its capacity, +0x14, read 0x200 in Kokiri Forest) and runs the model's update (`Model_Update`).
- A model's lights (`MODEL_LIGHTS_SIZE` bytes) decide how it is lit; a context no one lights draws
  the model black. `Actor_Draw` lights the actor's (`actor + 0x178`) each frame, as the N64's
  does: `LightContext_NewLights(&play->lightCtx, play->state.gfxCtx)`, `Lights_BindAll(lights,
  play->lightCtx's list head, &actor->world.pos)` (no position for actors with flag 0x400000), the
  lights' colour bytes 8 to 10 scaled by `play->actorLightScale`, `Lights_Draw(lights, ctx)`, then
  `ctx[MODEL_LIGHTS_ENV_ON] = 1` and `FUN_00368704(play->modelEnv, ctx)`.
- The rooms' models are lit otherwise, in `Gameplay_Draw` before the actors: `LightContext_NewLights`,
  `Lights_BindAll(lights, head, NULL)` (the scene's lights, no point lights) and `Room_LightAll`
  (0x45F064), which for each loaded room (`roomCtx`, +0x4C36 count, rooms 0x3C apart from +0x4C3C)
  calls `Lights_DrawRoom(lights, room model's lights)` (0x340F44; the model's lights are its +0x14,
  then +0x10). No light scale, no `modelEnv` step. A model lit this way matches the ground under it
  (z3d-mods' lawn grass, Kokiri Forest).
- `Gameplay_Draw` draws the rooms with `Room_Draw(play, room)` (0x2D9560), once for the current and once for the
  previous: every model of the room goes to `ModelQueue_Add`, none culled. `FUN_00317e30` (0x317E30) makes a
  room's models as it loads, one a model of a mesh entry, moved to the entry's centre; the entry's radius is not
  read. A model's parts (`MODEL_PARTS`) keep its CMB manager, and the manager its CMB's data, the room file's own.
- A model made but not drawn by an actor showed only once its `MODEL_DRAWN` byte was 1 (Kokiri
  Forest, z3d-mods' lawn grass).
- `Gameplay_Draw` calls `Actor_DrawAll` once, at `GAMEPLAY_DRAW_ACTORS_CALL`.

## The screens
`Graph_DrawFrame` draws both screens with one `Renderer`, top first (read):

| Call | At | What |
|---|---|---|
| `Renderer_BindTarget` (0x300588) with `RENDERER_TARGET_TOP` | | the top screen's framebuffer, 240x400 on its side, 480 across its rows with 3D off |
| the top screen's draws | | |
| `Renderer_TransferTarget` (0x300240), top | 0x41952C | the display transfer |
| `Renderer_BindTarget`, `RENDERER_TARGET_TOUCH` | 0x4197EC | the touch screen's, 240x320 |
| `Renderer_FillBlack` (0x2FFF7C) | 0x419820 | |
| `TouchScreen2D_BeginLayer0` (0x41EC2C), then 0x41D184, 0x41C4DC, 0x41AF88 | | its layers: the backdrop, the HUD and the pause screens, the ocarina, dialogs |
| 0x41C3C8 | | the touch screen's fills |
| `Renderer_TransferTarget`, touch | 0x4198B0 | |

- The top screen's draws (0x300328) go in five passes of `Renderer_Begin2D(renderer, camera, view)` (0x2FC258:
  the calls at 0x3003C8, 0x300438, 0x300478, 0x3004B8, 0x300504) and five of `Renderer_Begin3D` (0x2FC300).
  Both hand the camera's matrices to `Camera2D_SetMatrices`; the 2D one's projection is x 0 to 400, y 0
  to 240, kept from frame to frame; for the screen on its side its first row is clip x, from y, and its
  second clip y, from x.
- The lens flare (0x2D97E4) puts the sun on the screen with `FUN_00484d94`, reads the depth buffer
  there, and draws its 13 pieces along the line through (200, 120) with `LensFlare_DrawPiece(flare,
  place, piece, size, alpha)` (0x484F3C, its one call at 0x2D9B24), in the 2D pass's pixels.
- `TouchScreen2D_BeginLayer0` leaves the backdrop out while `gTouchPoint.backdropHidden` is not 0.
- `ScreenFill_Queue` (0x2D3F2C) queues every fill by lane: from `SCREEN_FILL_TOUCH_LANE` (6) on they are the
  touch screen's.
- So the touch screen's pass can be put on the top screen's framebuffer by binding that at its binding, once the
  top screen's draws are in it, and moving the transfer after it (z3d-mods `patch/oot3d/one_screen.cpp`).

## Fades

- A scene's fade-in is the transition's screen fill, not the scene's lights. `PlayState.transitionCtx`
  (+0x7D08) holds the transition's instance and its methods; for a fade the instance is a
  `TransitionFade` and `draw` (+0x1F0) is `TransitionFade_Draw` (0x45CD50), `start` (+0x1F4)
  `TransitionFade_Start` (0x460B1C). The update steps `timer` by 2 a tick and sets the fill's alpha
  from it (warp into Link's house: alpha 0xFF down by 0x19 or 0x1A a tick to 0 over ten ticks,
  `timer` 0 to 20, then `isDone` 1).
- `Gameplay_Draw` calls `transitionCtx.draw` while `transitionMode` (+0x7F12) is 3 or 0xB, or the
  transition's type is 0x38 or more, then `TransitionFade_Draw` on `transitionFadeFlash` (+0x7F14)
  every tick. `TransitionFade_Draw` reads only the fill's colour (alpha at +4, then blue, green,
  red) and draws nothing at alpha 0.
- The fade primitive `FUN_003339e8`(queue, lane, rgba, order) queues a fill of a whole screen:
  320x240 for lane 6 and up (the touch screen), 400x240 below. `TransitionFade_Draw` fills lane 4,
  and lane 6 too while the transition's type (+0) is below 2.
- `Gameplay_Draw` then fills the touch screen alone, black at the alpha in play +0x7F38: the whole
  screen (lane 6, order 0, its call at +0x240) while +0x7F38 equals +0x7F3C, else rectangles of
  it (`FUN_002e74c0`). After boot it fades the touch screen in with the title, its alpha
  reaching 0.64 while the transition's is 0.52 (harness, title from boot, 3.9 s).
- A place name's card fades by `ActorContext.titleCtx` (play +0x224C): `TitleCard_Update`
  (0x47953C) steps `alpha` (+0x12) and `intensity` (+0x14) with `Math_StepToS` in the update, up
  while `delayA` (+0x10) counts down and then down to 0, and the draw only reads them (Kakariko's
  first entry from `kf`, warp 0xDB: alpha 0x50, 0x55, 0x5A, 0x5F and intensity 0x90, 0x99, 0xA2,
  0xAB on four ticks).

## Material animations

- Texture scroll and the other material animations (CMAB files) play through `AnimPlayer`s
  (0x98 bytes, include/z3Danimation.hpp). `AnimPlayer_Update` (0x373BEC) adds `speed` to `frame`,
  wraps it at the animation's frame count when `loop` is set (holds it there otherwise), and
  applies the frame to each of its targets, which write the materials' texture coordinates.
  It does nothing while `paused` or the word at 0x54C8CC is set. 67 sites call it, actors' among them.
- The scene's are stepped in the draw: `Gameplay_Draw` calls `Scene_Draw` (0x45BFC4), which runs
  `AnimPlayer_Update` over the scene's lists (`SCENE_DRAW_ANIM_UPDATE_CALL*`) and then the scene's
  draw handler from the table at 0x549138 by `PlayState.sceneConfig`. One list's frames are set
  from the time of day first. Kokiri Forest's waterfall is the first list's one player (600
  frames, speed 1, looping; its frame read live 207, 208, ... a tick, the texture coordinates
  written right after by 0x40992C).
- A model's own material animation is the `AnimPlayer` at the model's +0xC: `Model_Update`
  (0x3FED90), reached from the draw's queueing of a model (0x372170), poses the model and then
  tail-branches to `AnimPlayer_Update` on it (`MODEL_UPDATE_MATERIAL_CALL`, r0 the player), so
  it is stepped in the draw section. Zora's Domain's waterfall is such a model's: `BgSpot07Taki_Draw`
  (0x29DDBC, actor 0x120) sets its player's speed and queues the model, and a write watch on
  the player's frame (entrance 0x108 from `kf`, frame 59 a tick on, speed 1, looping) shows each
  step written there with the draw's return address (0x29DEC4) in lr.

## Effects

- Kokiri Forest's floating light motes are `ObjectKankyo`'s fairies (actor 0x97, params 0;
  `ObjectKankyo_Draw` 0x297508 sends params 0 to 0x159B2C). The actor holds 64
  `ObjectKankyoEffect`s at +0x1A4, `PlayState.kankyoEffectCount` of them drawn; each fairy is
  drawn at `pos + base`. The update moves `pos` (about 0.5 to 1.3 units a tick) and steps
  `timer`; `base` stayed put while Link stood still. The draw steps `alpha` itself (up or down by
  10, 20 or 100 a tick by `state` and `timer`) and pushes each fairy into a billboard batch
  (0x371F1C, then 0x332A14 into the batch's arrays at +0x1E4), which its draw (0x3FC2F8) empties.
- Soft sprites (`EffectSs`, include/z3D.hpp), the N64 game's: 0x88-byte records with the N64
  types (`EffectSsType`, 0x25 none). `EffectSs_Spawn` (0x342C10) takes a record off the free list
  (`gEffectSsFreeHead` +0x80 up to `gEffectSsFreeTail`), or the lowest priority one in use, links
  it after `gEffectSsActiveHead` and calls its type's init. Those in use run from
  `gEffectSsActiveHead.next` to `gEffectSsActiveTail`. Each tick `life` counts down and the
  type's update runs, which works out the
  regs its draw reads: a ripple's (`EFFECT_SS_G_RIPPLE`, update 0x385DFC) radius eased from its
  start to its end by life and its alpha from life over lifespan, after a delay (regs[5]); a
  bubble (`EFFECT_SS_BUBBLE`, update 0x2AF890) sets `pos` x and z at random round `vec` each tick
  and rises until it meets the water's surface, where it spawns a ripple. `EffectSs_DrawAll`
  (0x479E70, from the play draw) binds the light list, then draws each record in use. In the Water Temple (entrance 0x10) the ripples and bubbles round Link
  are these, types 9 and 7.

## Lights

- The play state's light list (`PlayState.lightCtx.listHead`) is a chain of `LightNode`s from a
  pool of 32 (`LightContext_InsertLight`, 0x34FAA8, puts the new one first), each pointing at a
  `LightInfo` an actor owns. `Actor_Draw` and `EffectSs_DrawAll` bind the list for their models.
- The Fire Temple lobby's three torch flames over the stairs (entrance 0x165) are `En_Light`s
  (actor 0x0008, at (105, 260, -145), (0, 280, -140), (-105, 260, -145)). Each owns a `LightInfo`
  at +0x1B4 and `EnLight_Update` (0x211C30) sets its colour and radius again each tick from
  `Rand_ZeroOne` (`Lights_PointSetColorAndRadius`), so the flames' glow and the light on the
  stairs flicker at the tick rate.

- The scene's two directional lights close the list (`LightInfo.type` `LIGHT_DIRECTIONAL`), read live in Hyrule
  Field: the first bytes of a point light's place hold a signed byte direction (+0x4) and a colour
  (+0x7). The clock moves them a unit at a time, some ticks apart, each the other's opposite.

## The target arrow

- The yellow arrow that spins over a targetable actor (over a Stalchild in Hyrule Field at night,
  Navi hovering by it) is the Z-target arrow, not an effect: `Target_Draw` (0x47B124, the N64
  game's `func_8002C124`) draws it from `ActorContext` +0x6C (`PlayState` +0x20F8) during the
  draw. It turns the arrow about Y by `PlayState.gameplayFrames` (+0x5BF4, one a tick) times 3000
  binary angles (0x177 << 3, masked to 16 bits) and sets the matrix on its two models (0x3721E0
  at +0xADC and +0xAF8), so the turn steps once a tick. The angle in r0 is made a float and
  scaled by the unit in s1 (2 pi / 65536) for `Matrix_RotateY` (0x3735E8), called at +0xA6C
  (`TARGET_DRAW_ARROW_TURN_CALL`), as in MM3D. Found by write watches on the `TargetContext`'s model pointers in
  z3d-mods (`field` state): the models' rotation words, and nothing else of the arrow, change
  each tick.

## The scene transition's length

- `Play_Update` (0x2E2E60) runs it by `transitionMode` (+0x7F12): 1 sets the instance up, 2 starts it,
  3 calls `transitionCtx.update` (+0x7EF4) with the update rate (`REG(0x110 / 2)` of gRegEditor) each
  tick until `isDone` (+0x7F0C) says so. A fill lasts `gSaveContext` +0x5A6 (42; 20 for types 4 and
  5, 150 for 6 and 7) counted in that rate, a wipe moves by +0x5A7 (14).
- Going out to a scene with other music, mode 1 also calls `Audio_FadeOutScene` (0x4623F0): the
  sequences, the ambience and the sound effects fade over 21 ticks, and `transitionWait` (+0x7F10)
  holds the scene for as many, however short the fill is.
- Then `running` is 0, `init` is Play_Init, and the state is torn down and made again; nothing is
  drawn meanwhile.
