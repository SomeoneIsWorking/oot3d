# File select

How file select places what it draws, for moving it on the top screen under The One Screen
891b60e (USA `code.bin`). Runs are z3d-mods harness runs (`scratch/runs/<name>`), File 1 saved.

## Its quads

`gFileChoose` (0x504FA0) is the screen's object. `active` (+0x10) is not 0 while it is up;
The One Screen's `FileSelect_Active` reads it with `SaveContext.gameMode` 2.

When the screen opens, `FileChoose_InitQuads` (0x46B0F4) makes a batch of 184 quads (0x2FC694), keeps it
in `quads` (+0x30) and gives it its corners with `QuadBatch_SetRects`(batch, positions, sizes, count,
first): quad i is the rectangle `quadSizes[i]` (a table at 0x5055B8, width and height) at
`quadPositions[i]` (+0x58, x and y), in the touch screen's pixels from the top left; the sizes are
`gFileChooseQuadSizes`. The same call on the batch after it has run moves a quad. Nothing writes the corners again
while the screen is up (a write watch on BACK's for a second, fsprobe).

| Quads | What | Place |
|---|---|---|
| 173, 174 | BACK | 40x36 at (0, 204), 16x36 at (40, 204) |
| 118 to 120 | BACK lit | 50x38 and 8x38 at (0, 202) and (50, 202); 56x36 at (0, 204) |

At rest 118 to 120 are the ones on the screen, 120 the word and the arrow with its B, and 173 and 174 wait 400 to
the right of their places (their drawn corners, live).

Their cells in the sheet are `gFileChooseQuadUvs` and `gFileChooseQuadUvSizes`, set by `QuadBatch_SetUvs` in the same
function. A panel is an end, a one-texel middle stretched and the end again, mirrored by a width below 0
or drawn from its own cell. The ends' cells reach the very edge of the art, so a larger picture's filtering takes
in the cell beside it at each join. The dialog's (`gDialogQuadUvs`, `gDialogQuadUvSizes`) are laid out alike.

`FileChoose_Draw` (0x41F2E4) draws the batch, after the ocarina's, the save menu's and the dialog's draws in the
touch screen's layer 0 (read).

Found from the corners (four x, y, z vertices a quad) in the heap at file select, a write watch on
them while the screen opened (0x46B128), and the call at 0x46B144.

## The files, and a new one's name

`gSaveSlots` (0x55BEC0) holds the six files as they are on the card, 0x15C4 apart, and `gSaveSlotsUsed` (0x55BEA8) a word
for each that is not 0 when it is there: three of the game, then three of Master Quest. `FileSelect_LoadSlot`
(0x44735C) adds three to its slot when `FileSelect_IsMasterQuest(gQuest)`, and copies one into `gSaveContext`.

The keyboard is the dialog's: `Dialog_Update` (0x427CC0) fills the name being entered (0x55BE4C, UTF-16) with the
language's own Link as it opens, four letters by the call at `DIALOG_UPDATE_DEFAULT_NAME` or three in Japanese, and
draws a letter for each.

### The dialog's states

`Dialog_OpenName` (0x43E200, file select's one call at 0x4302A8, for the empty file chosen) only sets `gDialogState` to 1. Each
of the moving states lasts seven updates (`gDialogTimer`):

| `gDialogState` | What |
|---|---|
| 1 | opens: `Dialog_InitQuads`, the name emptied, `gDialogKind` 0 in Japanese, 2 else |
| 2 | the keyboard comes in; then the language's own Link is filled in |
| 3 | the keyboard goes; then `Dialog_Close` (0x2F4794), which frees all and sets 0 (CANCEL, BACK) |
| 4 | runs what `gDialogKind` says |
| 5, 6 | the keyboard goes, the question about the name (0x95A) comes in; then kind 4 |
| 7, 8 | No: back to the keyboard |
| 9, 10 | Yes: the question goes, "being written" (0x95B and 0x96A) comes in; then kind 5 |

`gDialogKind`: 0, 1 the Japanese keyboards, 2 and 3 the others, 4 the question, 5 writes the file, 6 says it is made (0x95C) until
a button or a touch, then closes. Kind 5 puts `gDialogName` in the save with its length, `gDialogNameLast` and one more when it is 7
with a letter there, and makes the file with 0x2FDAC8.

The name's letters are drawn one by one: `DialogLetter_Init`(letter, its UTF-16, x, y) on `Heap_New`(0x4C), kept in
`gDialogLetters`; `Dialog_PlaceLetters`(away) moves them, off the screen or into the boxes at the kind's height.

The keyboard's own update (0x43C8B8 for kind 2, 0x43E3C0 for 3) takes the stylus (0x2E83EC), then a press: L or R turn the page, A
types the key at `gDialogKeyRow` and `gDialogKeyColumn` (0x2E7ED4), B is `DialogName_Erase` (0x2E7CF4), or CANCEL with no letter
left, X is Shift, Y Caps, and Start puts the cursor on OK, which wants a letter that is no space (0x2E7DC4). The first letter typed empties
the name it opened with (`gDialogNameTouched`); each then goes in `gDialogName` at `gDialogNameLast`, `DialogName_ShowLetter`
(0x2E1844) draws it there, and the place moves on, to 7 at most.

## The dialog's quads

What is said over a screen ("Save completed.", a question with its answers) is one object at
0x5077F0, not file select's: its update (0x427CC0) runs by the state at +4, and state 1, each time a
dialog opens, calls `Dialog_InitQuads` (0x43DA14). That makes two batches, `gDialogBatches` (0x50785C):
one quad, and `DIALOG_QUADS` of them, each `gDialogQuadSizes[i]` (0x507A54) at
`gDialogQuadPositions[i]` (0x507864). It has a BACK of its own: quads 60 and 61, 40x36 at (0, 206) and
16x36 at (40, 206), and lit 57 to 59, placed as file select's. `Dialog_Draw` (0x428924) draws both batches (read).

## The touch screen's projection

Graph_DrawFrame draws the touch screen in four 2D layers, `TouchScreen2D_BeginLayer0` to `3`
(0x41EC2C, 0x41D184, 0x41C4DC, 0x41AF88). Each builds the same projection and hands it to
`Camera2D_SetMatrices` (0x3246EC; r0 the camera, r1 the projection, r2 the view), at +0x1CC,
+0x1C4, +0x1F0 and +0x1B8, always on `gTouchCamera2D` (0x5C58D8), as `TouchScreen2D_Begin` and
`FUN_0042a300` do. That camera is not the touch screen's alone: it is the renderer's one 2D
camera (+0x7320 of the object at 0x5BE5B8), and the top screen's draws set it too, through
`Renderer_Begin2D` and `Renderer_Begin3D` (calls at 0x2FC2A8 and 0x2FC34C), each handing it a projection
kept from frame to frame (+0 of the matrices in r1): the top screen's 2D one (clip y = 1 - x / 200)
and its 3D perspective, several times a frame (a ring of every call's camera, matrix, caller and
clip y scale, z3d-mods pauseframe 2026-12-08). Only the four layers' (and those two functions')
projection maps x 0 to 320; a patch that changes the projection it is handed in place compounds
on the top screen's kept matrices. The projection's rows, for the screen turned on its side: clip x = 1 - y / 120 and clip y
= 1 - x / 160, so x 0 to 320 fills the viewport. At file select layers 0, 1 and 3 run every frame
(a write watch on the view `Camera2D_SetMatrices` copies to 0x5B5018, by return address);
`TouchScreen2D_Begin` (0x3243A8, the same projection, from FUN_0032b770) does not.

The One Screen draws the touch screen's file select on the top screen with that projection and a
viewport of framebuffer rows 40 to 360 (`Presentation_Target`, `bind_target(..., 40, stereo,
320)`, at 0x6163FC), so a quad left of x 0 or right of 320 is cut off. z3d-mods widens both while
file select is up: rows 0 to 400, and clip y = 0.8 - x / 200 (x -40 to 360) in all four layers and `TouchScreen2D_Begin`'s pass, whose file select sky then keeps its aspect
instead of being stretched 400 / 320 (fs3).
Every quad stays where it was and BACK, moved 40 to the left, shows in the corner (fs-check). The
touch screen's own pass draws with the same projection, so on the touch screen itself file select
is narrowed to its middle 256 pixels; with The One Screen that screen is not shown.

## Its fades

The One Screen draws file select's fades (the dim after Start on a file, lane 6 of the queue at
0x5C0BA8) in its promoted pass: `Presentation_DrawQueued` binds a viewport of rows 0 to 400
(`glViewport`, 0x2FEABC, called at 0x616CC4), draws the fade, then binds rows 40 to 360 again
(0x616CE0). The fade is a quad over the touch screen's 0 to 320 drawn with the touch screen's
projection, so the wider viewport alone spreads it over the top screen. Under z3d-mods'
projection (x -40 to 360) that quad covers rows 40 to 360 only: the sides and BACK stay bright.
z3d-mods grows that one viewport by 400 / 320 about its middle (rows -50 to 450) while file select
is up, and the fade covers the whole screen (fade2, `inputtest file-fade`). The full touch-screen
quads at (0, 0) to (320, 240) are not the fade: widening them changed nothing.

Start on a file fades both screens from `FUN_0045d018` (called by `FUN_00450b40`): the touch
screen (lane 6, its primitive call at +0xB64, The One Screen's `file_fade_producer_b`), then the
top screen (lane 4, at +0xBB8), the same black at the same alpha. The One Screen draws its file
select over the game's own top screen, which still shows through at x 108 to 240 of the top
screen's 400 under z3d-mods' widening; there both fills land and the page is darker in a column
(pagefade: the top fill skipped, the column goes).

## The hand-over to play

`FUN_0045D018` is file select's main (the state's function pointer, set by its init 0x450B40): it
draws the sky and queues both fades with the alpha at `gFileChoose` +0x44 (read by 0x4814DC). The
touch screen's update, `FUN_0042F984` (from 0x41E9B0), steps the screen's state at `active`: in
states 10 and 11 (a file started, or left) a counter at +0x28 counts ticks and sets the alpha to
0.035 a tick, held at exactly 1.0; once the counter passes 30 it writes `active` 0 (0x431040) and
calls `FUN_0044735C`, which sets `SaveContext.gameMode` 0 and play as the next state. A write
watch on the fade queue's count (0x5C0BB0), `gameMode`, `active` and the renderer's command word
(0x5BE5DC) orders each tick (z3d-mods flashmenu fs-watch2, fs-watch3): the main's queued fade,
then the touch update, then the top pass's target (0x400), then the touch screen's (0x401), where
The One Screen's `FileSelect_Active` decides whether file select is drawn over the top screen.
So on the hand-over tick the fades were queued while file select was up, and The One Screen
already sees it gone: it shows the top screen's own pass alone, the sky under the top fill. By
then the alpha has been 1.0 for two ticks.
