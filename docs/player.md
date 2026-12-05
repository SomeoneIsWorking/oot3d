# Player: pushing blocks and climbing

USA build. The player's actions are N64 OoT's, with the same constants; the player runs at 30 Hz
here as there at 20, so a push or a climb takes the same number of frames and is faster in time.

## Actions

`Player_SetupAction` (0x36055C, `play, player, action, flags`) stores the action in
`Player.actionFunc` (+0x1708) after the old one's exit work; `Player_Update` runs it each frame.

## Pushing and pulling a block

`Obj_Oshihiki` is the dungeons' push block. Its update (0x286520) counts `timer` down and runs
`actionFunc` (+0x1BC).

1. `Player_Action_PushBlock` (0x142ED4; N64 `Player_Action_8084B898`) sets
   `PLAYER_STATE2_MOVING_DYNAPOLY` while the stick holds toward the block, and while it is set adds
   2 to the block's `DynaPolyActor.pushForce` through `DynaPolyActor_AddPush` (0x359678, s0 the
   force, r1 the yaw into `pushYaw`) and holds `Player.xzSpeed` at `PLAYER_PUSH_SPEED` (2), so Link
   walks with the block. `Player_Action_PullBlock` (0x142AD8) adds -2.
2. `ObjOshihiki_OnScene` and `ObjOshihiki_OnActor` (0x184BB4) start a push once `timer` is 0 and
   `|pushForce|` is above 0.001: `direction` takes the force, `PUSHBLOCK_SETUP_PUSH` is set and the
   action becomes `ObjOshihiki_Push`. Otherwise they clear the player's flag and the force.
3. `ObjOshihiki_Push` (0x3BD348) each frame: `pushSpeed` += 0.5, held to 2;
   `Math_StepToF(&pushDist, 20, pushSpeed)`; the block placed at home plus `pushDist` along
   (`yawSin`, `yawCos`), signed by `direction`; `ObjOshihiki_CheckFloor` (0x359464) fills the five
   floor probes. With the floor more than 0.001 below, it falls (`ObjOshihiki_SetupFall`,
   0x143A3C). At 20 it stops: `ObjOshihiki_CheckWall` (0x34A944, s0 the force) plays
   `PUSHBLOCK_SFX_BOUND` against a wall, home takes the position, the player's flag, the force,
   `pushDist` and `pushSpeed` clear, `timer` = 15, and it waits on the scene
   (`ObjOshihiki_SetupOnScene`, 0x21E8E4) or on the actor under it (`ObjOshihiki_SetupOnActor`,
   0x316000). `PUSHBLOCK_SFX_SLIDE` plays every frame.

One push: speeds 0.5, 1, 1.5, then 2 to 20 units, 12 frames; then 15 frames before the next.
The constants are `PUSHBLOCK_PUSH_*` in `z_obj_oshihiki.hpp`.

## Climbing

Every climb is an animation that moves Link, run by `SkelAnime_Update` (0x36B4EC, `skelAnime`,
`play`; N64 `LinkAnimation_Update`), which steps `curFrame` by `playSpeed` and returns 1 as a
once-played animation ends. How fast a climb goes is its `playSpeed`.

- `Player_Action_Climb` (0x4BE20C; N64 `Player_Action_8084BBE4`) runs on ladders and vine walls.
  Each frame it sets `skelAnime.playSpeed` (+0x294) from the stick: |stick y| times 0.05 (|stick x|
  times 0.0325 sideways on a wall), held to 1..3.35, with the sign of the current speed; then
  updates the animation (`SkelAnime_Update` on `skelAnime`, +0x254). A rung's animation ending
  starts the next, or at the top `Player_Action_ClimbOntoTop`, at the bottom the walk.
- `Player_Action_ClimbOntoTop` (0x4C6BA8) pulls Link over the top of a ladder or vine wall, its
  animation played once; only `Player_Action_Climb` sets it.
- `Player_Action_HangFromLedge` (0x4C6D34) hangs from a ledge; up on the stick sets
  `Player_Action_ClimbOntoLedge` (0x4C87F0), which plays the pull-up once and ends in the walk.
  `Player_Action_Climb` and FUN_00250AD0 set it too.
