#ifndef _VARIABLES_H_
#define _VARIABLES_H_

#include "z3D.hpp"

extern SaveContext gSaveContext; //0x00587958
extern MotionState gMotionState; //0x0055B240
// The soft sprite lists' sentinel records (EffectSs_Spawn, 0x342C10): those in use run from the
// active head's next to the active tail, the free ones likewise.
extern EffectSs gEffectSsActiveHead; //0x00598B10
extern EffectSs gEffectSsFreeHead; //0x00598B98
extern EffectSs gEffectSsActiveTail; //0x00598CA8
extern EffectSs gEffectSsFreeTail; //0x00598D30

extern f32 FLOAT_0054ac20;

struct DAT_0054ac24_struct {
    s8 unk_0;
    s8 unk_1;
    s16 unk_2;
};

extern DAT_0054ac24_struct DAT_0054ac24;

extern u32 gBitFlags[32]; //0x0053cb24
extern u16 gEquipMasks[4]; //0x0053cb0c
extern u16 gEquipNegMasks[4];
extern u32 gUpgradeMasks[8]; //0x0053cbc4
extern u32 gUpgradeNegMasks[8];
extern u8 gEquipShifts[4]; //0x0053cb08
extern u8 gUpgradeShifts[8]; //0x0053cb1c
extern u16 gUpgradeCapacities[8][4]; //0x0053cbe4
extern u32 gGsFlagsMask[4];
extern u32 gGsFlagsShift[4];
extern u8 gItemSlots[56];

extern CameraSetting sCameraSettings[78]; //0x00516ff0
// By Actor.targetMode (N64 sTargetRanges).
extern TargetRangeParams sTargetRanges[10]; //0x0050ca34

extern Hud gHud; //0x0050af34
extern MenuPad gMenuPad; //0x0050af0c
extern PadMgr gPadMgr; //0x0056559c
extern FileChoose gFileChoose; //0x00504fa0
// The items, gear and map screens' state words: MENU_SCREEN_CLOSED, or MENU_SCREEN_UP while theirs is up.
extern struct ItemMenu gItemMenu; //0x005066f8
// The touch screen's 2D camera: TouchScreen2D_Begin and each TouchScreen2D_BeginLayer set its matrices.
extern struct Camera2D gTouchCamera2D; //0x005c58d8
// Three words, at +4, +8 and +0xC; ItemMenu_Draw draws gItemMenu.unk_2C while any is 1, and
// ItemMenu_SameBowSwap and ItemMenu_ApplyLayout read them too.
extern s32 gItemMenuDrawFlags[4]; //0x0055b628
extern s32 gItemMenuState; //0x0050672c
extern s32 gItemMenuCursorNode; //0x00506760
extern s32 gGearMenuState; //0x00504484
extern s32 gMapMenuState; //0x00506ce8
// The save screen ("Save your progress?"): its state word, the same way.
extern s32 gSaveMenuState; //0x0050a530
// The pause screens' quad places, read when a screen opens: quad i is at quadPositions[i], two
// floats in the touch screen's pixels from the top left (docs/pause.md).
extern f32 gItemMenuQuadPositions[37][2]; //0x005067b8
// Their widths and heights, the same way.
extern f32 gItemMenuQuadSizes[37][2]; //0x005068e0
// The item screen's quads' cells in menu_item_parts00.ctxb, in its pixels, set by ItemMenu_Init.
extern f32 gItemMenuQuadUvs[37][2]; //0x00506b30
extern f32 gItemMenuQuadUvSizes[37][2]; //0x00506a08
extern f32 gGearMenuQuadPositions[41][2]; //0x005044dc
extern f32 gGearMenuQuadSizes[41][2]; //0x0050463c
extern struct GearMenu gGearMenu; //0x0050446c
// Each gear cell's item (GEAR_MENU_CELL_*); the bag, bomb bag, strength and scale cells name their
// first level's, the ocarina cell the Fairy Ocarina's.
extern s32 gGearMenuCellItems[27]; //0x00504e5c
// Each equip kind's equipped index (swords, shields, tunics), -1 none, which GearMenu_Update
// writes from SaveContext.equips.equipment each frame.
extern s32 gGearMenuEquipped[3]; //0x0055b518
extern struct Touch gTouch; //0x0050bb38
extern struct ModeSelect* gModeSelect; //0x0050bb50
// Not 0 while the keyboard or a dialog is up on the touch screen.
extern s32 gDialogState; //0x005077f4 // DIALOG_STATE_*
extern s32 gDialogKind; //0x005077f8 // what it does in DIALOG_STATE_RUNS: DIALOG_KIND_*
extern s32 gDialogKeyColumn; //0x00507800 // the key the pad's cursor is on
extern s32 gDialogKeyRow; //0x00507804 // -1 the pages' names, 0 to 4 the keys, DIALOG_ROW_BUTTONS CANCEL and OK
extern s32 gDialogNameLast; //0x00507814 // the letter of the name being entered the cursor is on, 7 once all are there
extern s32 gDialogOnOk; //0x00507818 // on DIALOG_ROW_BUTTONS: 1 OK, 0 CANCEL
extern s32 gDialogOnYes; //0x0050781c // the question's: 1 Yes, 0 No
extern s32 gDialogTimer; //0x00507834 // updates since a moving state began; each lasts 7
extern s32 gDialogNameTouched; //0x0050783c // 0 while the name is the one it opened with, which the first letter replaces
extern u16 gDialogName[8]; //0x0055be4c // the name being entered, UTF-16
extern void* gDialogLetters[8]; //0x0055be60 // its letters drawn, each DIALOG_LETTER_SIZE bytes
// File select's files, three of the game and three of Master Quest: not 0 for one that is there, and each as
// it is on the card (a SaveContext up to its checksum), SAVE_SLOT_SIZE apart.
extern u8 gQuest[0x20]; //0x00587934 // the quest chosen at the title: FileSelect_IsMasterQuest
extern s32 gSaveSlotsUsed[2 * SAVE_SLOTS]; //0x0055bea8
extern u8 gSaveSlots[2 * SAVE_SLOTS][SAVE_SLOT_SIZE]; //0x0055bec0
// The movie screen's draws of the touch screen by its state.
extern void* gMovieScreenTouchDraws[5]; //0x00534c94
extern struct TouchPoint gTouchPoint; //0x005043d4
// Audio_PlaySoundGeneral's usual frequency and volume scale (1.0) and reverb (0).
extern f32 gSfxDefaultFreqAndVolScale; //0x0054ac20
extern s8 gSfxDefaultReverb; //0x0054ac24
// What plays as the scene's ambience: with 10, Audio_FadeOutScene leaves one of its players as it is.
extern u8 gAmbienceKind; //0x0055a155
// The screen being drawn: 0 the first, 1 the second (MENU_BACKDROP_ONLY_*).
extern u8 gDrawnScreen; //0x0054c8c8
// The map screen's two layouts: the overworld map's, and one not drawn on it.
extern f32 gMapMenuQuadPositions[30][2]; //0x005073a0
extern f32 gMapMenuOtherQuadPositions[50][2]; //0x00506d60
extern f32 gMapMenuQuadSizes[30][2]; //0x00507490
extern f32 gMapMenuOtherQuadSizes[50][2]; //0x00506ef0
extern struct MapMenu gMapMenu; //0x00506cb0
extern f32 gSaveMenuQuadPositions[78][2]; //0x0050a54c
extern f32 gSaveMenuQuadSizes[78][2]; //0x0050a7bc
extern struct SaveMenu gSaveMenu; //0x0050a508
// File select's quads' widths and heights (FileChoose_InitQuads).
extern f32 gFileChooseQuadSizes[184][2]; //0x005055b8
// Their cells in the sheet, in its pixels: a corner, and a size whose width is below 0 for a mirrored cell.
extern f32 gFileChooseQuadUvSizes[184][2]; //0x00505b78
extern f32 gFileChooseQuadUvs[184][2]; //0x00506138
// The dialog over a screen (docs/file_select.md): its two batches, the second of DIALOG_QUADS quads, and theirs.
extern void* gDialogBatches[2]; //0x0050785c
extern f32 gDialogQuadPositions[62][2]; //0x00507864
extern f32 gDialogQuadSizes[62][2]; //0x00507a54
extern f32 gDialogQuadUvSizes[62][2]; //0x00507c44
extern f32 gDialogQuadUvs[62][2]; //0x00507e34
#define MENU_SCREEN_CLOSED 0
#define MENU_SCREEN_UP 2
// The ocarina screen (docs/ocarina.md): its state, and the entry of its song list on show, -1 for none.
extern struct OcarinaScreen gOcarinaScreen; //0x005093e4
extern s32 gOcarinaScreenState; //0x005093f8
extern u32 gOcarinaScreenNote; //0x00509410
extern s32 gOcarinaScreenNoteTouched; //0x00509430
// 1 while the page's button that turns to the other page works, and while the page takes the stylus.
extern s32 gOcarinaScreenCanTurn; //0x00509424
extern s32 gOcarinaScreenTakesStylus; //0x00509428
// The screen's one batch of quads, both pages' (docs/ocarina.md "Its quads"), and what builds it.
extern struct QuadBatch* gOcarinaScreenQuads; //0x005093ec
#define OCARINA_SCREEN_QUADS 108
extern f32 gOcarinaScreenQuadPositions[108][2]; //0x0050944c
extern f32 gOcarinaScreenQuadSizes[108][2]; //0x005097ac
extern f32 gOcarinaScreenQuadUvSizes[108][2]; //0x00509b0c
extern f32 gOcarinaScreenQuadUvs[108][2]; //0x00509e6c
// The song list's entries' notes, by entry (docs/ocarina.md "The song list"): how many, their numbers
// from 0 (L) to 4 (A), and each number's height on the page. OcarinaScreen_PlaceSongNotes draws the
// shown entry's at x 82, 24 apart, 16 by 16, with quads 39 to 46.
extern s32 gOcarinaListNoteCounts[12]; //0x004d53c8
extern s32* gOcarinaListNotes[12]; //0x004d541c
extern f32 gOcarinaListNoteRows[5]; //0x0050a1cc
#define OCARINA_LIST_NOTES 8
#define OCARINA_LIST_NOTES_X 82
#define OCARINA_LIST_NOTES_PITCH 24
#define OCARINA_SCREEN_QUAD_LIST_NOTES 39
// The letters on the play page's five notes, 19 by 22.
#define OCARINA_SCREEN_QUAD_LETTER_L 67
#define OCARINA_SCREEN_QUAD_LETTER_R 72
#define OCARINA_SCREEN_QUAD_LETTER_X 76
#define OCARINA_SCREEN_QUAD_LETTER_Y 80
#define OCARINA_SCREEN_QUAD_LETTER_A 84
#define OCARINA_SCREEN_CLOSED 0
#define OCARINA_SCREEN_SONG_LIST 4
// The stylus down on a page's two buttons, until it lifts: the one that puts the ocarina away and
// the one that turns to the other page.
#define OCARINA_SCREEN_SONG_LIST_LEAVE 6
#define OCARINA_SCREEN_SONG_LIST_TURN 7
#define OCARINA_SCREEN_PLAY_LEAVE 8
#define OCARINA_SCREEN_PLAY_TURN 9
#define OCARINA_SCREEN_PLAY 12
// The states that show the page notes are played on, a bit each: the rest show the song list. The list turns to it by
// 7, 10, 11, 12 and it turns to the list by 9, 13, 14, 3, 4; 16 and 15 open and close it, 1 and 2 the list.
#define OCARINA_SCREEN_PLAY_STATES ((1 << 5) | (1 << 8) | (1 << 9) | (1 << 11) | (1 << 12) | (1 << 13) | (1 << 15) | (1 << 16))
extern s32 gOcarinaSongListShown; //0x00509404
// The song list's entries in grid order, four to a row: each an ITEM_SONG_*.
extern u32 gOcarinaSongListItems[12]; //0x0050a3b0
// A song's notes: a count, then that many of the five notes' numbers, low to high.
extern u8 gOcarinaSongButtons[14][9]; //0x0054c222
#define OCARINA_SONG_BUTTONS_SIZE 9
// 1 while the audio's ocarina takes notes.
extern u8 gAudioOcarinaInputEnabled; //0x0054ac5c
extern TopHud gTopHud; //0x004fc648
extern Minimap gMinimap; //0x004fda6c
// The right edge of each map's art as Minimap_Update places it, near enough: what a mirrored map
// and its markers are turned about (x becomes the edge + 10 - x, 0x42AE04). Overworld maps by
// Minimap.map; dungeons' by map, then room.
extern f32 gMinimapWidths[24]; //0x004fd02c
extern s8* gMinimapRoomWidths[10]; //0x004fd004
extern void* gMenuTextures[26]; //0x0055b490
// The allocator of graphics objects (menu textures, models): its vtable[2] is alloc(self, size).
extern void* gGfxAllocator; //0x0055a1f4
// The allocator ZAR_GetCMBByIndex makes CMB managers with: its vtable[3] is
// alloc(self, size, file, line).
extern ArenaNode* gSystemArena; //0x00565500
extern void* gResourceAllocator; //0x0055a1e0
// The models' owner (docs/frame.md "Models"): its model factory and draw queue.
extern u8 gModelSystem[]; //0x005be5b8
// The allocator ModelFactory_Create makes a model's lights with: vtable[3] as gResourceAllocator's.
extern void* gModelLightsAllocator; //0x0055a1a8
extern MessageManager gMessageManager; //0x005c1878
extern ScreenSprites gScreenSprites; //0x005c3f58

extern GameInfo* gGameInfo;

#endif
