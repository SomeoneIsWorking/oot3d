# The ocarina: its screen, its notes and its songs

USA `code.bin`. "Live" is the z3d-mods harness on a child file in Kokiri Forest with the Fairy
Ocarina and the six non-warp songs written into the save; the rest is read from the disassembly
and marked so.

## The screen
The ocarina screen is the object at 0x5093E4. `gOcarinaScreenState` (+0x14, 0x5093F8):

| Value | Meaning | Seen |
|---|---|---|
| 0 `OCARINA_SCREEN_CLOSED` | not up | live |
| 4 `OCARINA_SCREEN_SONG_LIST` | the song list page | live |
| 12 `OCARINA_SCREEN_PLAY` | free play, waiting for notes | live |
| 6, 7 `OCARINA_SCREEN_SONG_LIST_LEAVE`, `_TURN` | the stylus down on the list's buttons | read |
| 8, 9 `OCARINA_SCREEN_PLAY_LEAVE`, `_TURN` | the stylus down on the play page's | read |
| 1, 3, 11, 16 | opening and page changes | read (jump table 0x425B18 in the update 0x425AB4) |
| 2, 15 | closing | read |

Under The One Screen the ocarina comes out on D-pad Right, ZR goes from the play page to the song
list, and A on the list puts the ocarina away (live, runs ctl-oca1, ctl-song2): the game puts it away
on B, and The One Screen's `Tos_Before` (0x615538, 891b60e's payload) exchanges A and B in the play
input while the ocarina is out.

A `_TURN` state is the stylus held on the button for the other page: the page turns when `Touch_InRect` says
it was lifted there (phase 2), and goes back to 3 when it was lifted elsewhere. So 7 written on the song
list without a stylus only closes and opens the list (live), and with that test answered it turns (live).
The update takes the button only while `gOcarinaScreenCanTurn` (+0x40, 0x509424) is 1, and the
stylus while `gOcarinaScreenTakesStylus` (+0x44, 0x509428) is set (read).

`OcarinaScreen_Draw` (0x426748) runs from `TouchScreen2D_BeginLayer0` (0x41EE74), so its models
reach the touch screen only. The One Screen's top screen copy is its own: its `Hud_Draw` (0x6145F4,
891b60e's payload) calls `Ocarina_Draw` (0x610D88) at 0x61462C (`EBFFF1D5`) while the frontend's
owner is the ocarina, which copies the ocarina's quads into its scene in the top screen's 400x240
pixels. A layout drawn after that call, from `TopHud_Draw`, lands on the top screen over the song
list (z3d-mods run oi40); one drawn inside `OcarinaScreen_Draw` does not show.

`Ocarina_Draw` places the song list at scale 0.85 centred on the top screen: x is
(width - 320 * 0.85) / 2, the width loaded by `vldr s6` at 0x610EB0 (`ED9F3A27`) from the literal
400.0 at 0x610F54, which the play page's branch (0x610E8C) shares. A different width there centres
the list in that many pixels from the left edge (z3d-mods run centre1).

The touch screen's own targets (read, `Touch_InRect` in the update 0x425AB4 and, for the notes, in
0x2F5CD4, which the play page runs): x, y, width, height in touch pixels.

| Page | Rect | What it does |
|---|---|---|
| play | 52, 61, 56, 32 | L's note |
| play | 216, 61, 56, 32 | R's note |
| play | 88, 145, 46, 46 | Y's note |
| play | 186, 145, 46, 46 | A's note |
| play | 137, 91, 46, 46 | X's note |
| both | 0, 202, 64, 64 | puts the ocarina away |
| both | 262, 202, 56, 38 | goes to the other page |
| song list | 16, 62, 300, 134 | the entry, by `TouchPoint_Get`'s point: 72 by 44 each |

A note lasts from the touch down until the point leaves its rect or lifts: +0x48 of the screen holds
the note's pad bit, copied to `gOcarinaScreenNote` (+0x2C, 0x509410) at the update's end, and
`gOcarinaScreenNoteTouched` (+0x4C, 0x509430) whether the stylus holds it. The audio's mapping takes
`gOcarinaScreenNote` (0x4258FC) in place of the pad's word at 0x41A8F0 (read), but The One Screen's
`Bridge_OcarinaMask`, called at 0x41A904, puts the pad's own history in its place, so under it a
touched note lights up and does not sound (z3d-mods touch-ocarina).

The One Screen's copy is each page's quads moved and scaled as a whole: the play page at 0.35 from
(280, 8), the song list at 0.85 from (64, 18) (its `config/layout.json`), so a point on the copy
is the page's point with that undone; X's and Y's notes change places on the copy.

## Its quads
Both pages are one batch of 108 quads, `gOcarinaScreenQuads` (0x5093EC), built by `OcarinaScreen_Init` (0x467CE0)
from `gOcarinaScreenQuadPositions` and the tables after it; each page's update shows its own and hides the rest
(read, and the tables dumped):

| Quads | What |
|---|---|
| 32 to 34, 48, 49, 51 to 57, 86, 87 | the bars, the title and BACK with its lit form |
| 73 to 76, 97, 98, 105 | X's note: its rim, light and press |
| 77 to 80, 99, 100, 106 | Y's note, the same |
| 67, 72, 76, 80, 84 | the five notes' letters: L, R, X, Y, A (read) |
| 39 to 46 | the song list's row of notes, the shown song's (read; see below) |

X's note is 49 right and 54 above Y's.

The ocarina behind the play page's notes is (231, 0, 274, 157) in `menu_okarina_parts00.ctxb` (512x256, one in each
language's folder under `menu/`): the sheet has the one painting, and a small one of it beside the buttons (read from the file).

`OcarinaScreen_Init` reads r6 as its caller left it: an override has to call it with r6 untouched.

## The song list
Twelve entries, four to a row. The cursor's column and row are the words at 0x5093FC and
0x509400, and `gOcarinaSongListShown` (0x509404) is the entry on show, column + row * 4 (live:
1 after one move right, 5 after a move down, 9 after another). `gOcarinaSongListItems` (0x50A3B0,
u32[12]) holds each entry's `ITEM_SONG_*` (live):

| Row | 0 | 1 | 2 | 3 |
|---|---|---|---|---|
| 0 | Lullaby | Sun | Minuet | Requiem |
| 1 | Epona | Time | Bolero | Nocturne |
| 2 | Saria | Storms | Serenade | Prelude |

A song is learned when its bit is set in `inventory.questItems`: `QUEST_SONG_MINUET` (6) to
`QUEST_SONG_STORMS` (17), the same order as `ITEM_SONG_MINUET` to `ITEM_SONG_STORMS`. Live: bits
12 to 17 written, the six non-warp entries show their tablets and the warp songs a bare note.

`OcarinaScreen_PlaceSongNotes` (0x2F67D4) lays out the shown song's notes: `gOcarinaListNoteCounts` (0x4D53C8)
and `gOcarinaListNotes` (0x4D541C) give each entry its count and its list, a note is a 16x16 quad at
x 82 + 24 * i and the row of `gOcarinaListNoteRows` (0x50A1CC) for its button; a hidden one is moved off the screen
(read).

Not seen: `gOcarinaSongListShown` on an entry that is not learned (read: -1).

## Notes
`PadMgr_RequestPadData` (0x41A874) maps the pad to the audio's ocarina input on every pad update.
At +0x98 (0x41A90C) r0 is the pad word the mapping reads; The One Screen's hook two instructions
before it has already swapped A and B there. The mapping passes notes only while the screen
takes them (read: 0x43C1EC returns 2 and the object's +0x44 is set):

| Note, low to high | Pad button | Number in `gOcarinaSongButtons` |
|---|---|---|
| D4 | L (`PAD_L`) | 0 |
| F4 | R (`PAD_R`) | 1 |
| A4 | Y (`PAD_Y`) | 2 |
| B4 | X (`PAD_X`) | 3 |
| D5 | A (`PAD_A`) | 4 |

Before it, `PadMgr_RequestPadData` asks `OcarinaScreen_IsNoteTouched` (0x2FF26C, its call at +0x78) and, told yes,
takes `OcarinaScreen_GetNote` (0x4258FC) in place of the pad's word (`gPadMgr.held`, 0x5655A0). It asks again at
+0x104 and only then lets the stick bend the note. The screen's own note comes from the stylus and from
`gMenuPad`, one at a time, once an update (0x2F5CD4) (read).

`gAudioOcarinaInputEnabled` (0x54AC5C) reads 1 on the play page (live).

## Songs
`gOcarinaSongButtons` (0x54C222, 14 rows of 9 bytes): a count, then the song's notes by the
numbers above (live dump). Rows 0 to 5 are the warp songs in quest order; then 6 Saria, 7 Epona,
8 Lullaby, 9 Sun, 10 Time, 11 Storms; 12 and 13 are filled at run time (read).

The game recognises a song from the pitches alone (read: the matcher at 0x47BD10 forces each
note's length). Live (z3d-mods run ctl-song3): the Song of Storms' six notes ORed into the pad
word at 0x41A90C, each held for four pad updates with four empty ones between, on the play page:
the staff fills, "You played the Song of Storms" shows and it rains.

## Not done
- The warp songs and the scarecrow's song were not played this way.
- The notes' timing limits are read, not measured: one update after a pitch change is dropped.
