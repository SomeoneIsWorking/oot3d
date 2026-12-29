# Camera

Findings from z3d-mods (its right-stick free camera), checked on the USA build in Azahar.

## The per-frame update
- `Play_Update` (0x2E2E60) updates the cameras at its end: the inactive ones in a loop
  (`bl Camera_Update` at +0x151C, 0x2E437C), then the active one, `cameraPtrs[activeCamera]`
  (+0x1540, 0x2E43A0). `Gameplay_Draw` (0x2E25F0) runs the active camera's update once more
  (+0x808, 0x2E2DF8) when the byte at `PlayState + 0x361` (`View.updateCamera`) is set, then
  `View_Apply` (0x4592D0, at +0x814), and clears it. The byte is set every tick in first person
  and with an aimed item, so there the drawn view is the one built from `Actor.focus` after the
  player's update; it reads 0 between ticks. Seen by a write watch on the view (Deku Tree,
  Slingshot aimed): the writes at 0x2E2DFC and 0x2E2E08 appear only while aimed.
  `Gameplay_Update` (0x45238C) calls `Play_Update` and tail-calls `Gameplay_Draw` (+0xA8).
- `Camera_Update(Vec3s* out, Camera* camera)` (0x2D84C4) picks the camera function as
  `sCameraFunctions[sCameraSettings[setting & 0xFF].cameraModes[mode & 0xFF].funcIdx]` (the `blx`
  at +0x420): `sCameraSettings` (0x516FF0, 78 entries of `CameraSetting`) and the function table
  (0x517260) keep the N64 layout and function order, so index 2 is `Camera_Normal1` (0x239FD8),
  4 `Camera_Normal3` and 22 `Camera_Jump1`. After the function it applies the quake offsets to a
  copy of eye and at, calls `View_LookAt(&play->view, eye, at, up)` (0x2D77DC) and stores the
  eye-to-at pitch and yaw in `camDir` (the write at 0x2D93EC); `out` receives `inputDir`.
- `camDir` holds binary angles with `at - eye = dist * (cos p sin y, sin p, cos p cos y)`: a
  negative pitch looks down on Link from above. Seen live: -0x68E at rest behind Link in Kokiri
  Forest; a camera placed by that formula at pitch -0x3000 looks down on him, at +0x1400 up from
  the ground.
- `dist` is the radius the camera function measured from `at` to `eyeNext`, the eye before
  collision, clamped into the setting's range (136.7 in Kokiri Forest at rest, 92.8 after a
  jump). A caller that writes `eye` must write the uncollided position to `eyeNext`, or `dist`
  follows every wall the eye was pushed off.
- `Camera_BGCheckInfo(camera, from, colChk)` (0x3553FC) reads only `colChk->pos`. It line-tests
  from `from` to `pos`; on a hit, or when `pos` is less than 5 units above the floor under it,
  `pos` becomes the hit point plus the polygon's normal, `poly` and `bgId` name the polygon and
  the result is `bgId + 1`. Otherwise `pos` moves one unit back toward `from` and the result is 0.

## The view's projections
- `View_ApplyPerspective(view, flags)` (0x478DEC, N64 `View_ApplyPerspective`) sets the viewport and the
  letterbox's scissor from the view's four sides, then builds three projections in the view: +0x54 from
  `fovy`, `zNear`, `zFar` (its first store at 0x478F2C), +0x94 with a zFar of 56000 and the fovy at +0x20
  while the byte at +0x1DB is set (0x478FD4), +0xD4 with a fovy of 45.4 (0x479058). Its aspect is the
  sides' (400 / 240), kept at +0x24. The function at 0x471B84 (N64 `View_Apply`: the flags are
  `view->flags & mask | mask >> 4`, 0x471B88) tail-calls it unless flag 8 asks for the orthographic one
  at 0x471B9C.
- `View_ApplyTo(view, mask)` (0x463CF8, N64 `View_ApplyTo`) does the same for the view that a scene
  transition's draw gets, on `Gameplay_Draw`'s stack: its one call is 0x2E2750. Flag 1 the viewing
  matrix, 2 the viewport, 4 the perspective, 8 the orthographic one.
- Scaling the first two rows of the three matrices after either widens what the view shows and nothing
  else: culling, the lights and `FUN_00368cc0` read the product `Gameplay_Draw` stores at play +0x5BB4
  after the call (0x2E26E0). z3d-mods, five window shapes from 4:3 to 632x1364.

## The view's distortion
- The N64 game's view distortion (hot rooms, under water) keeps its fields in `View` +0x1A4 to
  +0x1D7: `distortionOrientation` and `distortionScale` (the target), `curDistortionOrientation`
  and `curDistortionScale`, and `distortionSpeed` (0: none). The camera's update writes the target
  and the speed each tick (the writes at 0x2D9204 and 0x2D9228 in `Camera_Update`).
- `View_StepDistortion(view, projection)` (0x2CF9E0) does nothing at speed 0; at speed 1 it copies
  the target to the current one and sets the speed to 0; otherwise it moves the current one
  `speed` of the way to the target. It then rotates the projection by fixed unit turns about X,
  Y and Z, scales it by `curDistortionScale`, and turns it back. The draw's `View_Apply` path
  (0x478DEC) calls it on each of the view's three projections (+0x54, +0x94, +0xD4), so the
  current distortion moves three steps a draw: it is stepped in the draw.
- Dodongo's Cavern's first room (entrance 0x4, z3d-mods state `dd`): speed 0.4, orientation 0,
  the target scale's x and y between about 0.994 and 1.006 from tick to tick, so the whole picture
  shimmers by a few pixels at the screen's edges; the current scale lags it (a target 1.0025 after
  0.9951 drawn: 1.0009, 1.0046 ...). Seen by peeks a tick apart and a write watch on the view.

## Which settings follow Link
Mode 0 (`CAM_MODE_NORMAL`) of a setting runs `Camera_Normal1` for settings 0x01-0x04, 0x07-0x11
(the boss rooms), 0x2C, 0x2D, 0x34-0x37, 0x3A, 0x3B, 0x3D-0x3F, 0x41-0x43 and 0x47-0x4C. Setting
0x05 runs function 24 (`Jump3`), 0x06 (the horse) `Camera_Normal3`, 0x1E (the crawlspace)
function 20, and 0x12 and 0x13 function 3, `Camera_Normal2` (0x23AC98), in modes 0 and 13 (the
rest of their modes are a normal setting's); 0x14-0x4D otherwise run fixed, pivoting, door, start or
scripted functions. The table read whole from RAM: z3d-mods `scratch/lanes/openissues/runs/camtable`.
Kokiri Forest's camera data gives setting 0x12 on the boardwalk against a house's trunk: Link at
(639.5, 46, 883.8) runs `Camera_Normal2` with `at` (639.5, 90, 883.8). In a
normal setting, mode 1 (Z-targeting without a target, `CAM_MODE_Z_PARALLEL`) runs function 7,
modes 2-4 (targets and talking) 12, 14 and 27, first person and the aimed items (6-11) 19 and 66,
climbing 23, jumping and falling (13, 16) `Camera_Jump1`, hanging and pulling up onto a ledge (14)
42 (`Camera_Unique1`), the spin charge 30. Kokiri Forest's south-west log walkway sits 40 units over
the ground, so stepping back onto it from the ground runs mode 14 for about 11 ticks.

Settings read live (`Camera.setting`, File 1 as a child):

| Scene | Entrance | Setting |
|---|---|---|
| Kokiri Forest, Lon Lon Ranch, Graveyard, Temple of Time | 0xEE, 0x157, 0xE4, 0x53 | 0x01 |
| Hyrule Field, Hyrule Castle grounds | 0xCD, 0x138 | 0x02 |
| Inside the Deku Tree, Dodongo's Cavern | 0x00, 0x04 | 0x03 |
| Market entrance, Temple of Time exterior | 0x33, 0x171 | 0x19 |
| Market, Link's house, Know-It-All Brothers' house | 0xB1, 0xBB, 0xC9 | 0x1A |
| Scene 70 | 0x7A | 0x20 |
| Back alley | 0xAD | 0x46 |

Setting 0x46, the back alley's, runs function 79, a fixed view.

Modes read live in Kokiri Forest: 0 walking, 1 with L held, 6 in first person (The One Screen's
D-pad Left), 16 falling, 3 talking.

## Fields past the view
- From `play` (+0xD4) on, the fields sit at the N64's `Camera` offsets plus 0x48: `dist`, `fov`,
  `inputDir`, `camDir`, `status`, `setting`, `mode`, `bgCamIndex` (+0x190) and `prevSetting`
  (+0x19C) read live, `stateFlags` (+0x194) and `animState` (+0x1A6) from `Camera_Special9`
  (0x25BF08, function 0x46 in the table, the N64's `CAM_FUNC_SPEC9`), which stores both. The
  struct is 0x1BC long, eight bytes more than the N64's plus 0x48; where they sit is not known.
- The back alley's doors (entrance 0xAD) load another scene: opening one switches the camera to
  setting 0x21 (function 47, the N64's `CAM_SET_FREE0` number) with `animState` 0, not to the
  room door setting 0x1D (`CAM_SET_DOORC`, `Camera_Special9`).
- A door within a scene (the Fire Temple's lobby, entrance 0x165, the left door at -280, 0, 140)
  switches the main camera to setting 0x1D, whose mode 0 runs function 0x46,
  `sCameraFunctions[0x46]` = 0x25BF08 = `Camera_Special9` (setting 0x1C's mode 0 runs 0x2C).
  Read each tick: `animState` stays 1 for 21 ticks with the eye still, then becomes 2 (the store
  at 0x25C1DC) in the tick that writes `eye` and `eyeNext` once (0x25C328), from
  (-279.7, 48.4, 281.5) to (-228.7, 111.5, -13.1) on the door's far side: the door cut.
- `Camera_SetCSParams` is 0x2C4130, called by the cutscene's point-list commands; Grezzo's
  spline command 0x97 hands its pose to the cutscene camera through 0x33CB1C instead
  (docs/cutscene.md "The camera's shots").

## The crawlspace camera
Setting 0x1E's mode 0 runs function 20, `Camera_Subj4` (0x25CD80). Read live in Kokiri Forest's
crawlspace to the Kokiri Sword (entrance 0xEE; its camera data, index 9 of the static collision's
list, holds the line (-784, 132, 1037) to (-784, 132, 1401)).
- Run from `Play_Update`, it finds `View.updateCamera` clear, sets it to the camera's index | 0x50
  and returns, so the camera's whole work happens in `Gameplay_Draw`'s second update.
- There it puts `eyeNext` on the line nearest Link, moves Link onto it (his `world.pos` and yaw),
  adds 3000 to `subj4Phase` (+0x30, the store at 0x25D22C) and sways the eye and at by its sine
  times the camera's speed (+0x28, copied from +0x120 in the update). A write watch while Link
  crawls: +0x30 goes 0x4820, 0x53D8, 0x5F90 ... once a tick.
- `animState` (+0x1A6) 0 reads the line from the camera data under Link; for the next 10 runs
  (+0x36 counting down) the at and eye ease onto the line.

## The C-stick
The game never opens `ir:rst`. z3d-mods' patch reads the C-stick from that service's shared
memory itself.

## Checking it
z3d-mods' free camera replaces both `bl Camera_Update` calls for the active camera and, while the
selected function is `Camera_Normal1`, `Camera_Normal2`, `Camera_Jump1` or `Camera_Unique1`, places the eye on its own orbit around
the game's `at` after the game's update. In Kokiri Forest the C-stick turns the view around Link
and tilts it; L, first person and talking hand the view back on the same frame; the Market
and a running cutscene do not react; in Dodongo's Cavern's entrance corridor the eye stays inside
the walls.

## Camera looks that hold the player, and their end
Read from the disassembly and live in the z3d-mods harness (Dodongo's Cavern, entrance 0x0004,
the floor switch 0x012A at (955, 81, -919) that opens the shutter at (-840, 0, -1520); runs
`skip-watch`, `skip-switch-watch`).
- Stepping on the switch starts a look at the door: a write watch on `Player.csMode` (+0x12BC)
  shows 1 written at 0x200F94 (a `Camera_Demo*` function), `stateFlags1` gains
  `PLAYER_STATE1_IN_CUTSCENE`, and the look runs about 206 ticks.
- The look ends in `Camera_Finish` (0x46FB8C, N64's of the same name), which `Gameplay_Draw`
  tail-calls on the active camera (0x2E2E50). With the camera's timer (+0x1A8) at 0 it clears
  `PLAYER_STATE1_IN_CUTSCENE`, sets `csMode` 7 (0x46FC04, through 0x36E980) and hands the view
  back; the player's own code then sets `csMode` 0 (0x3344B4). Running `Play_Update` alone never
  ends a look: `Gameplay_Draw`'s second camera update (above) and `Camera_Finish` must run after
  each tick.
- While such a look holds the player, `GameState.buttonsPressed` (+0x18) never shows Start, though
  `buttonsHeld` (+0x14) does; in a locked door's or a chest's opening it shows in both.
- `Player_InBlockingCsMode` (0x35DB20): `stateFlags1 & 0x20000080` (`PLAYER_STATE1_DEAD |
  PLAYER_STATE1_IN_CUTSCENE`), `csMode`, `transitionTrigger` 20, `stateFlags1 & 1`, the byte at
  +0x172A & 0x80, and a spell's item action while magic is in use. `Gameplay_InCsMode` (0x37577C)
  is `csCtx.state` or `Player_InCsMode` (0x36A7A0), the same player terms.

## Held scenes timed (run `skip-door-watch`, `skip-switch-watch`, decomp/oot3d `docs/chest.md`)
- A small-key door (Bottom of the Well, `En_Door` params 0x109C at (-410, 0, -900)): A to the
  player free on the far side, 327 ticks held (`stateFlags1` 0x20000000, `csMode` 0).
- The switch's look above: 206 ticks (`csMode` 1, then 7).
- The Kokiri Sword's chest: about 246 ticks to the item's text.
