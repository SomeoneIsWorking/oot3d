#ifndef _Z3D_H_
#define _Z3D_H_

#include "z3Dactor.hpp"
#include "z3Dvec.hpp"
#include "z3Dcutscene.hpp"
#include "z3Ditem.hpp"
#include "z3Dobject.hpp"
#include "z3Danimation.hpp"
#include "z3Dcamera.hpp"
#include "z3Dcollision_check.hpp"
#include "z3Dbgcheck.hpp"
#include "z3Dsave.hpp"
#include "z3Dscene.hpp"
#include "color.hpp"
#include "math.hpp"
#include "ichain.hpp"
#include "stddef.hpp"
#include "regs.hpp"

typedef struct GraphicsContext GraphicsContext; //TODO

typedef struct {
    /* 0x0000 */ u32 size;
    /* 0x0004 */ void* bufp;
    /* 0x0008 */ void* head;
    /* 0x000C */ void* tail;
} TwoHeadArena; // size = 0x10

typedef struct {
    /* 0x000 */ s32    topyY;
    /* 0x004 */ s32    bottomY;
    /* 0x008 */ s32    leftX;
    /* 0x00C */ s32    rightX;
    /* 0x010 */ f32    fovy;  // vertical field of view in degrees
    /* 0x014 */ f32    zNear; // distance to near clipping plane
    /* 0x018 */ f32    zFar;  // distance to far clipping plane
    /* 0x01C */ char   unk_1C[0x014];
    /* 0x030 */ Vec3f  eye;
    /* 0x03C */ Vec3f  lookAt;
    /* 0x048 */ Vec3f  up;
    // The projections View_ApplyPerspective builds from fovy and the screen's sides, row major, for
    // the screen turned on its side: the first row is clip x, from the view's across, the second clip
    // y, from its up.
    /* 0x054 */ f32    projection[4][4];
    /* 0x094 */ f32    farProjection[4][4];   // zFar 56000, and its own fovy while +0x1DB is set
    /* 0x0D4 */ f32    fixedProjection[4][4]; // fovy 45.4, always
    /* 0x114 */ char   unk_114[0x090];
    // The view's distortion (hot rooms, under water; docs/camera.md "The view's distortion"): the
    // camera's update sets the target, View_StepDistortion steps the current one toward it in
    // the draw.
    /* 0x1A4 */ Vec3f  distortionOrientation;
    /* 0x1B0 */ Vec3f  distortionScale;
    /* 0x1BC */ Vec3f  curDistortionOrientation;
    /* 0x1C8 */ Vec3f  curDistortionScale;
    /* 0x1D4 */ f32    distortionSpeed; // 0: none
    /* 0x1D8 */ s8     flags;
    /* 0x1D9 */ s8     updateCamera; // set: Gameplay_Draw updates the active camera again (first person, aimed items)
    /* 0x1DA */ char   unk_1DA[0x002];
} View; // size = 0x1DC

typedef struct {
    /* 0x00 */ s32 enabled;
    /* 0x04 */ s32 timer;
} FrameAdvanceContext; // size = 0x8

typedef struct {
    /* 0x00 */ u8*  texture;
    /* 0x04 */ s16  unk_04;
    /* 0x06 */ s16  unk_06;
    /* 0x08 */ s16  unk_08;
    /* 0x0A */ s16  unk_0A;
    /* 0x0C */ s32  unk_0C;
    /* 0x10 */ u8   delayA;
    /* 0x11 */ u8   delayB;
    /* 0x12 */ s16  alpha;     // stepped by TitleCard_Update
    /* 0x14 */ s16  intensity; // stepped by TitleCard_Update
    /* 0x16 */ s16  unk_16;
} TitleCardContext; // size = 0x18

typedef struct {
    /* 0x00 */ u32    length; // number of actors loaded of this type
    /* 0x04 */ Actor* head;  // pointer to first actor of this type
} ActorListEntry; // size = 0x08

// Z-targeting's state, kept by Target_Update (FUN_0047974C, N64 func_8002C7BC) once a tick
// after the actors' updates (docs/player.md "Z-targeting").
typedef struct TargetContext {
    /* 0x00 */ char   unk_00[0x38];
    /* 0x38 */ Actor* arrowPointedActor; // the actor the arrow and Navi are over
    /* 0x3C */ Actor* targetedActor; // Player.focusActor once its lock is held
    /* 0x40 */ char   unk_40[0x64];
    /* 0xA4 */ Actor* forcedTargetActor; // taken for one tick over the others
    /* 0xA8 */ Actor* bgmEnemy;
    /* 0xAC */ Actor* nextTargetActor; // the nearest targetable actor but the held one: L's next
    /* 0xB0 */ char   unk_B0[0x80];
} TargetContext; // size = 0x130

typedef struct {
    /* 0x0000 */ u8     unk_00;
    /* 0x0001 */ char   unk_01[0x01];
    /* 0x0002 */ u8     unk_02;
    /* 0x0003 */ u8     unk_03;
    /* 0x0004 */ char   unk_04[0x04];
    /* 0x0008 */ u8     total; // total number of actors loaded
    /* 0x0009 */ char   unk_09[0x03];
    /* 0x000C */ ActorListEntry actorLists[12];
    /* 0x006C */ TargetContext targetCtx;
    struct {
        /* 0x019C */ u32    swch;
        /* 0x01A0 */ u32    tempSwch;
        /* 0x01A4 */ u32    unk0;
        /* 0x01A8 */ u32    unk1;
        /* 0x01AC */ u32    chest;
        /* 0x01B0 */ u32    clear;
        /* 0x01B4 */ u32    tempClear;
        /* 0x01B8 */ u32    collect;
        /* 0x01BC */ u32    tempCollect;
    }                   flags;
    /* 0x01C0 */ TitleCardContext titleCtx;
} ActorContext; // TODO: size = 0x1D8

typedef struct CutsceneContext {
    /* 0x00 */ char  unk_00[0x4];
    /* 0x04 */ void* segment;
    /* 0x08 */ u8    state;
    /* 0x09 */ char  unk_09[0x0B];
    /* 0x14 */ s32   unk_14;
    /* 0x18 */ s32   endFrame; // copied from the script's end frame each frame
    /* 0x1C */ f32   unk_1C;
    /* 0x20 */ u16   frames;
    /* 0x22 */ u16   unk_22;
    /* 0x24 */ s32   subCamId;
    // The start frame of the eye and at point lists last handed to Camera_SetCSParams (0x2C4130).
    /* 0x28 */ u16   camEyeSplinePointsAppliedFrame;
    /* 0x2A */ u16   camAtSplinePointsAppliedFrame;
    /* 0x2C */ u16   unk_2C;
    /* 0x2E */ u16   unk_2E;
    /* 0x30 */ char  unk_30[0x04];
    /* 0x34 */ s8    camAtReady;
    /* 0x35 */ s8    camEyeReady;
    /* 0x36 */ char  unk_36[0x02];
    /* 0x38 */ void* camAtPoints;
    /* 0x3C */ void* camEyePoints;
    /* 0x40 */ CsCmdActorAction* linkAction;
    /* 0x44 */ CsCmdActorAction* npcActions[10]; // "npcdemopnt"
    /* 0x6C */ char  unk_6C[0x18];
    // The camera shot: command 0x97's segment covering the frame (-1 for none), also set when an
    // at point list starts a shot.
    /* 0x84 */ s32   camShot;
    /* 0x88 */ void* camSpline; // command 0x97's "ccb" payload
} CutsceneContext; // size >= 0x8C

typedef struct OcLine OcLine; //TODO
#define COLLISION_CHECK_AT_MAX 50
#define COLLISION_CHECK_AC_MAX 60
#define COLLISION_CHECK_OC_MAX 50
#define COLLISION_CHECK_OC_LINE_MAX 3

typedef struct {
    /* 0x000 */ s16 colAtCount;
    /* 0x002 */ u16 sacFlags;
    /* 0x004 */ Collider* colAt[COLLISION_CHECK_AT_MAX];
    /* 0x0CC */ s32 colAcCount;
    /* 0x0D0 */ Collider* colAc[COLLISION_CHECK_AC_MAX];
    /* 0x1C0 */ s32 colOcCount;
    /* 0x1C4 */ Collider* colOc[COLLISION_CHECK_OC_MAX];
    /* 0x28C */ s32 colOcLineCount;
    /* 0x290 */ OcLine* colOcLine[COLLISION_CHECK_OC_LINE_MAX];
} CollisionCheckContext; // size = 0x29C

struct ZARFileTypeEntry {
    /* 0x00 */ u32 numFiles;
    /* 0x04 */ u32 filesListOffset;
    /* 0x08 */ u32 typeNameOffset;
    /* 0x0C */ u32 unk_0C;
};

struct ZARInfo {
    void* FUN_003532c0(s32 index);
    void* GetQDBByIndex(s32 index);
    void* GetCMABByIndex(s32 index);

    /* 0x00 */ void* buf;
    /* 0x04 */ char unk_04[0x08];
    /* 0x0C */ ZARFileTypeEntry* fileTypes;
    /* 0x10 */ char unk_10[0xC];
    /* 0x1C */ s32 filetypeMap[11];
    /* 0x48 */ char unk_48[0x04];
    /* 0x4C */ void*** cmbPtrs;  /* Really, this is a pointer to an array of pointers to CMB managers,
                                    the first member of which is a pointer to the CMB data */
    /* 0x50 */ void*** csabPtrs; /* Same as above but for CSAB */
    /* 0x54 */ char unk_54[0x04];
    /* 0x58 */ void*** cmabPtrs; /* Same as above but for CMAB */
    /* 0x5C */ void*** unk_5C;
    /* 0x60 */ void*** qdbPtrs;
    /* 0x64 */ char unk_64[0x0C];
}; // size = 0x70

typedef struct {
    /* 0x00 */ s16 id;
    /* 0x02 */ char unk_02[0x06];
    /* 0x08 */ s32 unk_08;
    /* 0x0C */ char unk_0C[0x4];
    /* 0x10 */ ZARInfo zarInfo;
} ObjectStatus; // size = 0x80

typedef struct {
    /* 0x000 */ u8 num;
    /* 0x001 */ char unk_01[0x3];
    /* 0x004 */ ObjectStatus status[OBJECT_EXCHANGE_BANK_MAX];
} ObjectContext; // size = 0x984

typedef struct {
    /* 0x00 */ char filename[0x40];
    /* 0x40 */ u32 size;
} ObjectFile;

typedef struct {
    /* 0x00 */ s16   id;
    /* 0x02 */ Vec3s pos;
    /* 0x08 */ Vec3s rot;
    /* 0x0E */ s16   params;
} ActorEntry; // size = 0x10

typedef struct GameAllocEntry {
    /* 0x00 */ struct GameAllocEntry* next;
    /* 0x04 */ struct GameAllocEntry* prev;
    /* 0x08 */ u32 size;
    /* 0x0C */ u32 unk_0C;
} GameAllocEntry; // size = 0x10

typedef struct {
    /* 0x00 */ GameAllocEntry base;
    /* 0x10 */ GameAllocEntry* head;
} GameAlloc; // size = 0x14

// GameState.buttonsHeld bit 12: no button of the console; Azahar's Debug button sets it.
#define PAD_DEBUG (1 << 12)
// The item buttons the pad has: X uses equips.buttonItems[2], Y buttonItems[1].
#define PAD_X (1 << 10)
#define PAD_Y (1 << 11)
// With X and Y, the ocarina's five notes from low to high: L, R, Y, X, A (docs/ocarina.md).
#define PAD_A (1 << 0)
#define PAD_R (1 << 8)
#define PAD_L (1 << 9)
// ItemMenu_UpdateCursor's: B puts a moved item back, the + pad moves the cursor.
#define PAD_B (1 << 1)
#define PAD_RIGHT (1 << 4)
#define PAD_LEFT (1 << 5)
#define PAD_UP (1 << 6)
#define PAD_DOWN (1 << 7)

// The A button's label (InterfaceContext.doAction): the N64's numbers, the word cells of hud_all00.ctxb
// in column order (docs/hud.md). CHECK, RETURN, DROP, SPEAK, NEXT and NONE were seen live.
typedef enum {
    /* 0x00 */ DO_ACTION_ATTACK,
    /* 0x01 */ DO_ACTION_CHECK,
    /* 0x02 */ DO_ACTION_ENTER,
    /* 0x03 */ DO_ACTION_RETURN,
    /* 0x04 */ DO_ACTION_OPEN,
    /* 0x05 */ DO_ACTION_JUMP,
    /* 0x06 */ DO_ACTION_DECIDE,
    /* 0x07 */ DO_ACTION_DIVE,
    /* 0x08 */ DO_ACTION_FASTER,
    /* 0x09 */ DO_ACTION_THROW,
    /* 0x0A */ DO_ACTION_NONE, // no label; the sheet's cell is "Navi"
    /* 0x0B */ DO_ACTION_CLIMB,
    /* 0x0C */ DO_ACTION_DROP,
    /* 0x0D */ DO_ACTION_DOWN,
    /* 0x0E */ DO_ACTION_SAVE,
    /* 0x0F */ DO_ACTION_SPEAK,
    /* 0x10 */ DO_ACTION_NEXT,
    /* 0x11 */ DO_ACTION_GRAB,
    /* 0x12 */ DO_ACTION_STOP,
    /* 0x13 */ DO_ACTION_PUTAWAY,
    /* 0x14 */ DO_ACTION_REEL
} DoAction;
// The sheet's word cells: Swap and Equip follow Reel.
#define DO_ACTION_WORDS 23

typedef struct InterfaceContext {
    /* 0x000 */ char unk_000[0x226];
    /* 0x226 */ u16 doAction; // DO_ACTION_*: TopHud_Update shows its label on the A button
    /* 0x228 */ u16 unk_228; // equal to doAction when read
    /* 0x22A */ char unk_22A[0x06];
    /* 0x230 */ s16 naviCalling; // not 0 while Navi has something to say: the view icon is Navi
    /* 0x232 */ char unk_232[0x42];
    /* 0x274 */ u8 numHorseBoosts; // the carrots left: EnHorse_Update copies the ridden horse's count (0x14AFBC)
    /* 0x275 */ char unk_275[0x03];
    /* 0x278 */ u16 hbaAmmo; // the arrows left in horseback archery: the B button's count in B_BUTTON_HORSEBACK_ARCHERY
    /* 0x27A */ char unk_27A[0x0A];
    /* 0x284 */ u16 buttonAlphas[4]; // 0xFF with the item buttons enabled, 0x46 disabled, 0 in a text box or cutscene
    /* 0x28C */ u16 topHudAlpha; // TopHud_Update hides the top screen's HUD at 0: 0xFF in play and text, 0 in a cutscene
    /* 0x28E */ char unk_28E[0x04];
} InterfaceContext; // size = 0x292

// MenuTextures_Load (0x481194) loads each as "rom:/menu/<language>/<name>": mbstowcs to UTF-16
// (MENU_TEXTURE_PATH_LENGTH), FileRequest_New(path, 0, 0, 0), FileRequest_Wait, then a texture
// object of TEXTURE_SIZE from gGfxAllocator, Texture_Init(texture, FileRequest_Data(request), 0, 0),
// then SystemArena_Free of the data and FileRequest_Delete.
#define MENU_TEXTURE_PATH_LENGTH 0x106
#define TEXTURE_SIZE 0x54
// A menu texture's slot in gMenuTextures (the order of the name table at 0x4D4010).
#define MENU_TEXTURE_HUD 1 // hud_all00.ctxb
#define MENU_TEXTURE_TOP_PARTS 2 // menu_top_parts00.ctxb
#define MENU_TEXTURE_ITEM_PARTS 3 // menu_item_parts00.ctxb, 256x256
#define MENU_TEXTURE_ITEM_ICONS 10 // icon_item_menu00.ctxb
// icon_item_menu00.ctxb: item id n is the cell at column n % 12, row n / 12 (HudItemButtons_SetIcon).
#define ITEM_ICON_SIZE 42
#define ITEM_ICON_COLUMNS 12

// The top screen's HUD (gTopHud): the A button's label, the map markers and the minimap.
typedef struct TopHud {
    /* 0x00 */ u8 drawNode78; // TopHud_Draw draws node78 while not 0
    /* 0x01 */ char unk_01[0x17];
    /* 0x18 */ void* quads; // eight quads: 1 the label, 2 and 3 the map's player and entrance markers, 7 the B button's ring (TopHud_UpdateButtons)
    /* 0x1C */ char unk_1C[0x24];
    /* 0x40 */ void* bButton; // the B button's item and count (the bow while mounted, a minigame's item); HudItemButtons_Draw draws it
    /* 0x44 */ char unk_44[0x04];
    /* 0x48 */ s32 bButtonMode; // B_BUTTON_* (TopHud_SetBButtonMode)
    /* 0x4C */ s32 doAction; // the label shown: InterfaceContext.doAction, -1 once DO_ACTION_NONE has gone
    /* 0x50 */ s32 prevDoAction;
    /* 0x54 */ char unk_54[0x04];
    /* 0x58 */ s32 hidden; // TopHud_Draw draws nothing while not 0
    /* 0x5C */ char unk_5C[0x0C];
    /* 0x68 */ s32 minimapOn; // the player's switch (TopHud_ToggleMinimap); the map and its markers draw while 1
    /* 0x6C */ char unk_6C[0x0C];
    /* 0x78 */ void* node78;
} TopHud;

// TopHud.bButtonMode: what the top screen's B button holds. HudItemButtons_Init picks the item,
// TopHud_Update the count.
#define B_BUTTON_NONE 0
#define B_BUTTON_SHOOTING_GALLERY 1 // the slingshot (child) or the bow, with shootingGalleryStatus - 1
#define B_BUTTON_BOWLING 2 // ITEM_BOMBCHU with bombchuBowlingStatus
#define B_BUTTON_FISHING 3 // ITEM_FISHING_POLE, no count
#define B_BUTTON_HORSEBACK_ARCHERY 4 // the bow with InterfaceContext.hbaAmmo
#define B_BUTTON_MOUNTED 5 // the bow with the save's arrows; nothing without a bow
// TopHud.quads' B button ring and the offset TopHud_UpdateButtons gives it with no B button, off
// the screen (QuadBatch_SetOffsets).
#define TOP_HUD_QUAD_A 0 // the A button's letter; TopHud.node78 is its ring
#define TOP_HUD_QUAD_A_LABEL 1
#define TOP_HUD_QUAD_PLAYER 2 // the map's marker of the player
#define TOP_HUD_QUAD_ENTRANCE 3 // and of where they came in
// A word that blinks near the foot, eight frames on and eight off, 64 by 18; while it is not shown
// FUN_0042bf00 puts its corners at x 400, just past the screen.
#define TOP_HUD_QUAD_BLINKING 4
#define TOP_HUD_QUAD_B_RING 7
#define TOP_HUD_B_RING_HIDDEN_X 420.0f
#define TOP_HUD_B_RING_HIDDEN_Y 240.0f

// An arena block's header, the block's data after it (docs/notes/arena.md); gSystemArena's first
// word is its first block.
typedef struct ArenaNode {
    /* 0x00 */ s16 magic;
    /* 0x02 */ u16 isFree;
    /* 0x04 */ u32 size; // without the header
    /* 0x08 */ struct ArenaNode* next;
    /* 0x0C */ struct ArenaNode* prev;
} ArenaNode; // size 0x10

// Main_Init (0x416608) makes gGfxAllocator's heap, and names its size twice (docs/notes/arena.md).
#define MODEL_HEAP_SIZE 0x500000
#define MAIN_INIT_MODEL_HEAP_ALLOC 0x198 // mov r0, the size asked of the system arena
#define MAIN_INIT_MODEL_HEAP_MAKE 0x1D0 // mov r2, the size the heap is made with

// The minimap (gMinimap).
typedef struct Minimap {
    /* 0x00 */ char unk_00[0x08];
    /* 0x08 */ void* model; // the map's: drawn, with the icons, by Minimap_Draw; its transform at +0xC
    /* 0x0C */ char unk_0C[0x0C];
    /* 0x18 */ void* layout; // NULL in a scene without a map
    /* 0x1C */ char unk_1C[0x04];
    /* 0x20 */ void* icons; // two sets of icons on the map, each one's model at +4, its QuadBatch at +8
    /* 0x24 */ void* pageIcons; // the same on the pause screens' dungeon map (0x2F013C, from MapMenu_Draw)
    /* 0x28 */ void* otherIcons;
    /* 0x2C */ void* otherPageIcons;
    /* 0x30 */ s32 sceneNum;
    /* 0x34 */ s32 map; // the dungeon's, or the overworld map's from SCENE_SPOT00 on (gMinimapWidths)
    /* 0x38 */ char unk_38[0x08];
    /* 0x40 */ s32 room; // the dungeon's room on show
} Minimap;

// The message file as the message manager holds it (QmFile_Find, QmFile_At; docs/message.md).
typedef struct QmFile {
    /* 0x00 */ char unk_00[0x04];
    /* 0x04 */ u8* data; // the file: "QM", version 4, the message count, then the entries
    /* 0x08 */ u8* entries; // QM_ENTRY_SIZE each, sorted by number
    /* 0x0C */ u32 size;
} QmFile; // size = 0x10

// A message's entry in the file: its number, three words, then each language's text as an
// offset from the file's start and a length, MessageManager.language's pair.
#define QM_ENTRY_SIZE 0x60
#define QM_ENTRY_TEXTS 0x10
#define QM_ENTRY_TEXT_SIZE 8

// The message manager (gMessageManager), the object Message_GetState reads.
typedef struct MessageManager {
    /* 0x000 */ char unk_000[0x1C];
    /* 0x01C */ QmFile messages; // message/<language>/<language>.qm (MessageManager_Init, 0x2F41F8)
    /* 0x02C */ u8 font[0x0C]; // a QbfFont: ltn16.qbf, every renderer's font
    /* 0x038 */ char unk_038[0xF00];
    /* 0xF38 */ u8 boxMode; // 0 with no text box up
    /* 0xF39 */ char unk_F39[0x03];
    /* 0xF3C */ s32 language; // the text pair of a QM entry each message is read from
    /* 0xF40 */ char unk_F40[0x70];
    /* 0xFB0 */ s32 answers; // how many the text asks for, on its last lines
    /* 0xFB4 */ s32 answerTexts[4]; // the text each goes on to, -1 none
    /* 0xFC4 */ s32 answer; // the one the cursor is on, 0 the first
} MessageManager;

// The manager's laid-out text, the number of its lines, and the box that draws it.
#define MESSAGE_MANAGER_TEXT 0xAC4
#define MESSAGE_MANAGER_LINES 0xBD8 // s32
#define MESSAGE_MANAGER_BOX 0x44 // MessageBox

// File select (gFileChoose, docs/file_select.md). Its quads are made once when the screen opens:
// quad i is quadSizes[i] at quadPositions[i], in the touch screen's pixels from the top left.
typedef struct FileChoose {
    /* 0x00 */ char unk_00[0x10];
    /* 0x10 */ u32 active; // not 0 while file select is up (with SaveContext.gameMode 2)
    /* 0x14 */ char unk_14[0x1C];
    /* 0x30 */ void* quads; // FILE_CHOOSE_QUADS of them
    /* 0x34 */ char unk_34[0x24];
    /* 0x58 */ f32 quadPositions[184][2];
} FileChoose;

#define FILE_CHOOSE_QUADS 184
#define FILE_CHOOSE_QUAD_BACK_LIT 118 // to 120: the BACK button lit
#define FILE_CHOOSE_QUAD_BACK 173 // and 174: the BACK button

// Dialog_Update's call that copies Link into the name being entered (outside Japanese, which copies its own).
#define DIALOG_UPDATE_DEFAULT_NAME 0x1F8
#define DIALOG_QUADS 62
#define DIALOG_LETTER_SIZE 0x4C
#define DIALOG_LETTER_X 75 // the first's, in the touch screen's pixels; each next one's 22 on
#define DIALOG_LETTER_PITCH 22
#define DIALOG_LETTER_Y 10
// gDialogState (docs/file_select.md "The dialog's states").
#define DIALOG_STATE_OPENS 1
#define DIALOG_STATE_RUNS 4
#define DIALOG_STATE_WRITES 10 // the question moves off, then DIALOG_KIND_WRITES
// gDialogKind.
#define DIALOG_KIND_LETTERS_LAST 3 // 0 to 3 take letters
#define DIALOG_KIND_QUESTION 4
#define DIALOG_KIND_MADE 6 // says the file is made, until a button
#define DIALOG_ROW_BUTTONS 5
#define DIALOG_QUAD_BACK_LIT 57 // to 59: the BACK button lit
#define DIALOG_QUAD_BACK 60 // and 61: the BACK button

// A touch screen layout's quads (docs/pause.md, "Quad batches"). Each frame the drawn corners are
// rebuilt as the base corners plus each quad's offset (QuadBatch_ApplyOffsets), so an offset moves a quad.
typedef struct QuadBatch {
    /* 0x00 */ s32 count;
    /* 0x04 */ f32 textureSize[2]; // its sheet's, in pixels: QuadBatch_SetUvs divides by it
    /* 0x0C */ Vec3f* corners; // four a quad: the base corners, set with its rect
    /* 0x10 */ Vec3f* drawnCorners; // four a quad
    /* 0x14 */ f32* uvs; // eight a quad (QuadBatch_SetUvs)
    /* 0x18 */ f32* colors; // sixteen a quad: four RGBA corners
    /* 0x1C */ Vec2f* offsets; // one a quad, added to its base corners
} QuadBatch;

#define HUD_ITEM_BUTTONS_MAX 64

// A count drawn in digits beside an item (HudItemButtons.counts).
// HudItemButtons_SetRect puts its digits at the icon's x + 18, sized for a 42 pixel icon.
typedef struct HudCount {
    /* 0x00 */ char unk_00[0x04];
    /* 0x04 */ s32 digits; // the most it draws, the ones first
    /* 0x08 */ QuadBatch* quads; // one a digit, the ones first; a digit not drawn is offset away
} HudCount;

// A layout of item icons with their counts: the touch screen HUD's buttons and the item screen's grid
// (HudItemButtons_Init, _SetIcon, _SetRect, _UpdateAmmo, _Draw). Its model draws its batch with
// one sheet, the item icons' unless MenuModel_SetTexture binds another.
typedef struct HudItemButtons {
    /* 0x000 */ char unk_000[0x04];
    /* 0x004 */ void* model; // MenuModel_SetTexture's
    /* 0x008 */ void* drawn; // the model's entry in the draw list; HudItemButtons_Draw draws it
    /* 0x00C */ HudCount* counts[HUD_ITEM_BUTTONS_MAX]; // one an icon, none with noCounts
    /* 0x10C */ QuadBatch* quads; // one an icon
    /* 0x110 */ char unk_110[0x110];
    /* 0x220 */ s32 noCounts; // HudItemButtons_Init's last argument: 0 counts, 1 none and plain white quads, else none
    /* 0x224 */ s32 count;
    /* 0x228 */ s32 items[HUD_ITEM_BUTTONS_MAX]; // HudItemButtons_SetIcon's
    /* 0x328 */ s32 amounts[HUD_ITEM_BUTTONS_MAX]; // the count each shows, -1 for none
    /* 0x428 */ s32 kind; // 0 and 1 a layout of items; 2 to 8 the top screen's B button's (TopHud.bButtonMode + 1)
    /* 0x42C */ s32 bButtonAmount;
    /* 0x430 */ char unk_430[0x04];
    /* 0x434 */ u8 counted[HUD_ITEM_BUTTONS_MAX]; // whether its count is drawn
} HudItemButtons; // size = 0x474

// The item screen's button letters (I, X, Y and II), ItemMenu.buttonLetters; ItemButtonLetters_Update runs it.
typedef struct ItemButtonLetters {
    /* 0x00 */ char unk_00[0x08];
    /* 0x08 */ QuadBatch* quads; // ITEM_BUTTON_LETTERS of them, the batch at +0x48
    /* 0x0C */ char unk_0C[0x3C];
    /* 0x48 */ QuadBatch batch;
} ItemButtonLetters;

#define ITEM_BUTTON_LETTER_X 0 // their quads: the letters right of each button of the column
#define ITEM_BUTTON_LETTER_Y 1
#define ITEM_BUTTON_LETTER_I 2
#define ITEM_BUTTON_LETTER_II 3
#define ITEM_BUTTON_LETTERS 4

// The item screen (gItemMenu, docs/pause.md).
// The stylus as the game reads it each frame (gTouch); Touch_InRect tests its point against a rect,
// first its flag for the asked phase: 0 at +0x06, 1 at +0x08, 2 at +0x0A, 3 at +0x10, others none.
typedef struct Touch {
    /* 0x00 */ char unk_00[0x02];
    /* 0x02 */ u16 x; // in the touch screen's pixels
    /* 0x04 */ u16 y;
    /* 0x06 */ u16 phase0;
    /* 0x08 */ u16 phase1;
    /* 0x0A */ u16 phase2;
    /* 0x0C */ char unk_0C[0x04];
    /* 0x10 */ u16 phase3;
} Touch;

// The stylus's point alone (gTouchPoint), which TouchPoint_Get (0x2F9484) hands out by field.
typedef struct TouchPoint {
    /* 0x00 */ u8 held;
    /* 0x01 */ char unk_01[0x01];
    /* 0x02 */ u16 x; // in the touch screen's pixels
    /* 0x04 */ u16 y;
    /* 0x06 */ char unk_06[0x0A];
    /* 0x10 */ struct MenuBackdrop* backdrop;
    /* 0x14 */ char unk_14[0x0C];
    /* 0x20 */ s32 backdropHidden; // TouchScreen2D_BeginLayer0 leaves the backdrop out while not 0
    /* 0x24 */ s32 drawsTouchScreen; // TouchScreen2D_BeginLayer0 draws nothing while 0
} TouchPoint;

// The two screens' renderer (docs/frame.md "The screens"): the one Graph_DrawFrame draws with.
typedef struct Renderer {
    /* 0x00 */ void* vtable;
    /* 0x04 */ u8 ready;
    /* 0x05 */ char unk_05[0x1F];
    /* 0x24 */ u32 target; // RENDERER_TARGET_*, as Renderer_BindTarget last bound it
    /* 0x28 */ char unk_28[0x10];
    /* 0x38 */ u32 topFramebuffer; // 480x400 at 2x across the rows, or 240x400 an eye in 3D
    /* 0x3C */ u32 touchFramebuffer; // 240x320
    /* 0x40 */ char unk_40[0x35];
    /* 0x75 */ u8 stereo;
} Renderer;
#define RENDERER_TARGET_TOP 0x400
#define RENDERER_TARGET_TOUCH 0x401
#define RENDERER_TARGET_TOP_RIGHT_EYE 0x410

// The fill queue's lanes: from this one on the touch screen's, below it the top screen's (docs/frame.md "Fades").
#define SCREEN_FILL_TOUCH_LANE 6

// The screen the title's PRESS START leads to, on the touch screen: which quest, and its records.
// A sprite of it. Its edges are drawn about x + pivotX, y + pivotY, `scale` times as far from there.
typedef struct ModeSelectSprite {
    /* 0x00 */ f32 x; // in the touch screen's pixels, from its top left
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 width;
    /* 0x0C */ f32 height;
    /* 0x10 */ char unk_10[0x10]; // its cell
    /* 0x20 */ f32 pivotX;
    /* 0x24 */ f32 pivotY;
    /* 0x28 */ f32 scale;
    /* 0x2C */ char unk_2C[0x10];
} ModeSelectSprite; // size = 0x3C

typedef struct ModeSelect {
    /* 0x00 */ char unk_00[0x06];
    /* 0x06 */ u8 choosing; // 1 while the quests are up; before it only the background and the prompt are drawn
    /* 0x07 */ char unk_07[0x02];
    /* 0x09 */ u8 drawn; // its layer draws nothing while 0
    /* 0x0A */ char unk_0A[0x12];
    /* 0x1C */ ModeSelectSprite background; // the first sprite ModeSelect_QueueSprite is given
    /* 0x58 */ char unk_58[0xB4];
    /* 0x10C */ ModeSelectSprite prompt; // PRESS START
} ModeSelect;

// MovieScreen (Sheikah Stone visions, the credits' films): its state picks both screens' draws.
typedef struct MovieScreen {
    /* 0x000 */ char unk_000[0x104];
    /* 0x104 */ u32 state; // MOVIE_SCREEN_*
} MovieScreen;
#define MOVIE_SCREEN_SELECTING 1 // 0 and 1: the list is up on the touch screen

// The pause screens' BACK as their updates hit-test it, at x 4, 52 by 32 (its y 202 or 204).
#define PAUSE_BACK_TOUCH_X 4
#define PAUSE_BACK_TOUCH_WIDTH 52
#define PAUSE_BACK_TOUCH_HEIGHT 32

// A sprite as it is shown; a button is hit-tested by its place here (0x2FD7D4 to 0x2FD82C).
typedef struct ScreenSpriteShown {
    /* 0x00 */ char unk_00[0x3C];
    /* 0x3C */ f32 place[2];
} ScreenSpriteShown;

// A sprite of gScreenSprites, by the touch screen's pixels.
typedef struct ScreenSprite {
    /* 0x00 */ char unk_00[0x30];
    /* 0x30 */ f32 animated[2]; // its place as its animation has it
    /* 0x38 */ char unk_38[0x2C];
    /* 0x64 */ ScreenSpriteShown* shown;
    /* 0x68 */ char unk_68[0x04];
    /* 0x6C */ u8 visible;
    /* 0x6D */ char unk_6D[0x13];
    /* 0x80 */ f32 place[2];
    /* 0x88 */ char unk_88[0x2C];
} ScreenSprite; // size 0xB4

// The sprites the boss gallery's page and others are made of, each screen's by number, NULL where
// there is none (0x468E90 and 0x307840 read them so).
typedef struct ScreenSprites {
    /* 0x0000 */ char unk_0000[0xD30];
    /* 0x0D30 */ ScreenSprite* top[256];
    /* 0x1130 */ ScreenSprite* touch[256];
} ScreenSprites;

// The boss gallery's Quit: its plate's and word's sprites, 58 by 38 at (0, 202).
#define SCREEN_SPRITE_BOSS_QUIT 55
#define SCREEN_SPRITES_BOSS_QUIT 4
// BossGallery_Update keeps the stylus's y at +8 of what is at +0x3F4 of its page, x at +4 before it.
#define BOSS_GALLERY_UPDATE_STYLUS 0x114

// The gear screen (gGearMenu): built once with the pause menus (PauseMenus_Init calls
// GearMenu_Init); gGearMenuState is its +0x18.
// The save prompt (gSaveMenu): built once with the pause menus (PauseMenus_Init calls
// SaveMenu_Init); gSaveMenuState is its +0x28.
typedef struct SaveMenu {
    /* 0x00 */ char unk_00[0x08];
    /* 0x08 */ QuadBatch* quads; // from gSaveMenuQuadPositions and gSaveMenuQuadSizes
} SaveMenu;

typedef struct GearMenu {
    /* 0x00 */ char unk_00[0x0C];
    /* 0x0C */ QuadBatch* quads; // from gGearMenuQuadPositions and gGearMenuQuadSizes
    /* 0x10 */ void* icons; // a HudItemButtons of GEAR_MENU_CELLS - 1 icons
    /* 0x14 */ char unk_14[0x04];
    /* 0x18 */ s32 state; // gGearMenuState: 2 up, 3 and 4 an equip's flight, 10 closing
    /* 0x1C */ s32 closeTimer; // 0 as B closes the screen
    /* 0x20 */ s32 cursor; // the cursor's cell (GEAR_MENU_CELL_*), moved by the pad through a table of neighbours
    /* 0x24 */ s32 shownCell; // the cell whose name the message box shows; a new cursor shows 0x700 + its item
    /* 0x28 */ s32 pressedCell; // the cell the stylus went down on; -1 none
} GearMenu;

// The gear screen's cells, as GearMenu_CellOwned and the cursor number them; gGearMenuCellItems
// holds each one's item. Swords, shields and tunics three each (GearMenu_Equip's categories 0 to 2),
// the medallions, the stones, the ocarina, the Stone of Agony, the Gerudo's Card, the skulltula
// token (owned with any), the bullet bag or quiver by age, the bomb bag, the strength upgrade, the
// scale (each owned as its level's item) and the heart pieces (owned as their count).
#define GEAR_MENU_CELL_SWORDS 0
#define GEAR_MENU_CELL_SHIELDS 3
#define GEAR_MENU_CELL_TUNICS 6
#define GEAR_MENU_CELL_MEDALLIONS 9
#define GEAR_MENU_CELL_STONES 15
#define GEAR_MENU_CELL_OCARINA 18
#define GEAR_MENU_CELL_AGONY 19
#define GEAR_MENU_CELL_CARD 20
#define GEAR_MENU_CELL_TOKEN 21
#define GEAR_MENU_CELL_BAG 22
#define GEAR_MENU_CELL_BOMB_BAG 23
#define GEAR_MENU_CELL_STRENGTH 24
#define GEAR_MENU_CELL_SCALE 25
#define GEAR_MENU_CELL_HEART_PIECES 26
#define GEAR_MENU_CELLS 27
#define GEAR_MENU_EQUIP_KINDS 3

// The pad as PadMgr_RequestPadData read it last, before the game state's input (GameState.buttonsHeld).
typedef struct PadMgr {
    /* 0x00 */ void* reader;
    /* 0x04 */ u32 held;
} PadMgr;
// PadMgr_RequestPadData + 0x78: its call of OcarinaScreen_IsNoteTouched that takes OcarinaScreen_GetNote's notes
// in place of the pad's word (docs/ocarina.md "Notes").
#define PAD_MGR_NOTE_TOUCHED_CALL 0x78

// The pad as the menus read it (Pad_Pressed, Pad_Repeated): each word the second of its pair when
// the first is 0.
typedef struct MenuPad {
    /* 0x00 */ char unk_00[0x08];
    /* 0x08 */ u32 pressed;
    /* 0x0C */ u32 pressedFirst;
    /* 0x10 */ char unk_10[0x10];
    /* 0x20 */ u32 repeated;
    /* 0x24 */ u32 repeatedFirst;
} MenuPad;

// The map screen (gMapMenu): built once with the pause menus (PauseMenus_Init calls MapMenu_Init),
// not again when it opens.
typedef struct MapMenu {
    /* 0x00 */ char unk_00[0x10];
    /* 0x10 */ QuadBatch* quads; // the overworld layout's, from gMapMenuQuadPositions
    /* 0x14 */ QuadBatch* otherQuads; // from gMapMenuOtherQuadPositions
} MapMenu;

// ItemMenu_UpdateCursor and ItemMenu_UpdateTouch move an item from a node (from*) to a node or
// one of the buttons (to*), the held item's icon following.
typedef struct ItemMenu {
    /* 0x00 */ u16 fromX; // the moved item's node's place, as ItemMenu_NodePosition puts it
    /* 0x02 */ u16 fromY;
    /* 0x04 */ u16 toColumn; // where a dragged item is over (ItemMenu_UpdateTouch)
    /* 0x06 */ u16 toRow;
    /* 0x08 */ u16 toX;
    /* 0x0A */ u16 toY;
    /* 0x0C */ u16 swapLine[4]; // from x, y, to x, y; set with swapStart when a move starts
    /* 0x14 */ u16 swapStart[4];
    /* 0x1C */ void* model; // draws quads with menu_item_parts00.ctxb (ItemMenu_Init)
    /* 0x20 */ void* drawn; // the model's entry in the draw list; ItemMenu_Draw draws it first
    /* 0x24 */ QuadBatch* quads; // the screen's, from gItemMenuQuadPositions and gItemMenuQuadUvs
    /* 0x28 */ void* unk_28; // ItemMenu_Draw draws it last while stateStep is 2 or more
    /* 0x2C */ void* unk_2C; // drawn while any of gItemMenuDrawFlags is 1
    /* 0x30 */ ItemButtonLetters* buttonLetters;
    /* 0x34 */ s32 state; // gItemMenuState
    /* 0x38 */ s32 stateStep; // 1 as the state turns 12
    /* 0x3C */ HudItemButtons* items; // its icons and quads are the layout's nodes (ITEM_MENU_NODES)
    /* 0x40 */ HudItemButtons* unk_40; // these three layouts are drawn last (docs/pause.md)
    /* 0x44 */ HudItemButtons* held; // the moved item's icon, 52 px over its node (ItemMenu_PlaceHeld)
    /* 0x48 */ HudItemButtons* unk_48;
    /* 0x4C */ void* unk_4C; // drawn by 0x441FCC after the letters; not the cursor's corners (z3d-mods run inv1)
    /* 0x50 */ s32 fromNode;
    /* 0x54 */ s32 toNode;
    /* 0x58 */ s32 swapTimer; // 0 as a move starts
    /* 0x5C */ s32 swapDelay; // 0 as a move starts
    /* 0x60 */ s32 closeTimer; // 0 as B closes the screen (state 14)
    /* 0x64 */ s32 aimedNode; // ItemMenu_PlaceCursor's: cursorColumn + cursorRow * ITEM_MENU_COLUMNS
    /* 0x68 */ char unk_68[0x08];
    /* 0x70 */ s32 pressedNode; // the node the stylus went down on; -1 none
    /* 0x74 */ s32 chosenNode; // the moved item's node, as the move is accepted (state 9)
    /* 0x78 */ s32 cursorColumn; // to ITEM_MENU_COLUMNS - 1, the last the button nodes
    /* 0x7C */ s32 cursorRow;
    /* 0x80 */ char unk_80[0x04];
    /* 0x84 */ s32 itemsDelay; // while above 0 ItemMenu_Draw counts it down instead of drawing items
    /* 0x88 */ s32 savedColumn; // the cursor's node as a move starts; -1 none
    /* 0x8C */ s32 savedRow;
    /* 0x90 */ char unk_90[0x04];
    /* 0x94 */ s32 cornersColumn; // where ItemMenu_PlaceCursor aims the corners; -1 off the screen
    /* 0x98 */ s32 cornersRow;
    /* 0x9C */ char unk_9C[0x10];
    /* 0xAC */ s32 cursorTimer; // 0 as the cursor moves
    /* 0xB0 */ void* cursor; // the cursor's corners (ItemMenu_PlaceCursor)
    /* 0xB4 */ void* targetCursor; // the corners on a move's node, aimed with MenuCursor_Aim
} ItemMenu;

// The menus' sounds (Audio_PlaySoundGeneral, with gSfxDefaultFreqAndVolScale and gSfxDefaultReverb).
#define SFX_MENU_DECIDE 0x100048D
#define SFX_MENU_CURSOR 0x100048E
#define SFX_MENU_CANCEL 0x100048F
#define SFX_DIALOG_KEY 0x10004BF // a letter goes in at the name's keyboard, or out

#define ITEM_MENU_COLUMNS 6
// The grid's top left and pitch, 11, 7 and 48 pixels, are three copies of float literals:
// The grid's place, node (col, row) at left + pitch * col, top + pitch * row, is literals in four
// functions: ItemMenu_NodePosition's places the items, ItemMenu_UpdateCursor's the cursor,
// ItemMenu_UpdateTouch's maps a touch to an item (with 1 / pitch) and ItemMenu_PlaceCursor's aims
// the cursor's corners 2 px outside the node. Each is the offset of its literal in the function.
#define ITEM_MENU_NODE_POSITION_TOP 0xC0
#define ITEM_MENU_NODE_POSITION_PITCH 0xCC
#define ITEM_MENU_NODE_POSITION_LEFT 0xD0
#define ITEM_MENU_UPDATE_CURSOR_PITCH 0x324
#define ITEM_MENU_UPDATE_CURSOR_LEFT 0x328
#define ITEM_MENU_UPDATE_CURSOR_TOP 0x32C
#define ITEM_MENU_UPDATE_TOUCH_LEFT 0x30C
#define ITEM_MENU_UPDATE_TOUCH_INVERSE_PITCH 0x310
#define ITEM_MENU_UPDATE_TOUCH_TOP 0x314
#define ITEM_MENU_UPDATE_TOUCH_PITCH 0x32C
#define ITEM_MENU_PLACE_CURSOR_PITCH 0x114
#define ITEM_MENU_PLACE_CURSOR_TOP 0x118
#define ITEM_MENU_PLACE_CURSOR_LEFT 0x120
// ItemMenu_PlaceCursor aims the corners at cornersColumn and cornersRow, 2 px up and left of the
// node, but at the button nodes (5, 11, 17, 23) at their own places (269, 5), (273, 71),
// (261, 123) and (269, 189), and off the screen at (400, 240) while cornersColumn is -1.
// ItemMenu_NodePosition's button nodes are at (271, top), (275, 73), (263, 125) and (271, 191).
// ItemMenu_Update hit-tests BACK and the tabs with Touch_InRect (0x33F428: x, y, width, height in
// touch pixels, inclusive, and the stylus's phase on the stack), each rect three times as
// immediates; these are the offsets of the calls. BACK (4, 204, 52, 32), Items (182, 198, 72, 42),
// Gear (66, 204, 54, 34), Map (124, 206, 54, 34).
#define ITEM_MENU_BACK_TOUCH_CALL_0 0x140
#define ITEM_MENU_BACK_TOUCH_CALL_1 0x2B8
#define ITEM_MENU_BACK_TOUCH_CALL_2 0x780
#define ITEM_MENU_ITEMS_TOUCH_CALL_0 0x168
#define ITEM_MENU_ITEMS_TOUCH_CALL_1 0x280
#define ITEM_MENU_ITEMS_TOUCH_CALL_2 0x7EC
#define ITEM_MENU_GEAR_TOUCH_CALL_0 0x190
#define ITEM_MENU_GEAR_TOUCH_CALL_1 0x1FC
#define ITEM_MENU_GEAR_TOUCH_CALL_2 0x858
#define ITEM_MENU_MAP_TOUCH_CALL_0 0x1BC
#define ITEM_MENU_MAP_TOUCH_CALL_1 0x318
#define ITEM_MENU_MAP_TOUCH_CALL_2 0x8C4
#define ITEM_MENU_ROWS 4
// ItemMenu_UpdateCursor's wraps of the cursor's column: cmp r0, #6 after a move right, movmi r0, #5
// after a move left.
#define ITEM_MENU_CURSOR_RIGHT_WRAP 0x754
#define ITEM_MENU_CURSOR_LEFT_WRAP 0x7A4
// ItemMenu_Update's bl HudItemButtons_UpdateAmmo for ItemMenu.items, which rebuilds its quads.
#define ITEM_MENU_UPDATE_ITEMS_CALL 0x1178
// ItemMenu_Init's last call (bl 0x2EB628), after every layout of the screen is built.
#define ITEM_MENU_INIT_LAST_CALL 0x430
// ItemMenu_Draw's bl HudItemButtons_Draw for the layout at +0x40, after the grid, the cursor and
// the letters.
#define ITEM_MENU_DRAW_LAYOUT_40_CALL 0x88
// ItemMenu_Draw's draw of the screen's model (`blx r1`), before every layout.
#define ITEM_MENU_DRAW_MODEL_CALL 0x20

// The pause screens' BACK quads (docs/pause.md): BACK lit and its two more, then BACK and one more.
#define ITEM_MENU_QUAD_PANEL 0 // and 1: the grid's panel, its left half and its right half mirrored, rimmed at the top only
#define ITEM_MENU_QUAD_TABS 9 // to 11: Gear, Map and Items
#define ITEM_MENU_QUAD_TAB_FRAMES 28 // to 36: the tabs' frames, three quads each
#define ITEM_MENU_QUAD_TAB_BAR 6 // to 8: the tabs' bar from x 64, its left end, its middle stretched to 248 and its right end
#define ITEM_MENU_QUAD_BACK_LIT 3
#define ITEM_MENU_QUAD_BACK 26
#define ITEM_MENU_QUAD_COLUMN 12 // the item buttons' column: the stone under it
#define ITEM_MENU_QUAD_COLUMN_BUTTONS 13 // to 24: its four buttons' frames
#define ITEM_MENU_QUAD_ROUND_BUTTON 19 // to 21: the upper round button, its shadow's left and right halves and its stone
#define ITEM_MENU_ROUND_BUTTON_QUADS 3
#define GEAR_MENU_QUAD_BACK_LIT 25
#define GEAR_MENU_QUAD_BACK 30
// Its tabs as the item screen's: the bar, the faces of Gear, Map and Items, and their frames.
#define GEAR_MENU_QUAD_TAB_BAR 18 // to 20
#define GEAR_MENU_QUAD_TABS 21 // to 23
#define GEAR_MENU_QUAD_TAB_FRAMES 32 // to 40
// PauseMenus_Init's call of GearMenu_Init.
#define PAUSE_MENUS_GEAR_MENU_INIT_CALL 0x2E0
// GearMenu_Update's calls of Touch_InRect for BACK (4, 202, 52, 32) and the tabs, twice each: Gear
// (66, 198, 72, 42), Items (200, 206, 54, 34), Map (142, 206, 54, 34).
#define GEAR_MENU_BACK_TOUCH_CALL_0 0xD4
#define GEAR_MENU_BACK_TOUCH_CALL_1 0x650
#define GEAR_MENU_GEAR_TOUCH_CALL_0 0xFC
#define GEAR_MENU_GEAR_TOUCH_CALL_1 0x688
#define GEAR_MENU_ITEMS_TOUCH_CALL_0 0x130
#define GEAR_MENU_ITEMS_TOUCH_CALL_1 0x5CC
#define GEAR_MENU_MAP_TOUCH_CALL_0 0x160
#define GEAR_MENU_MAP_TOUCH_CALL_1 0x740
#define MAP_MENU_QUAD_BACK_LIT 7 // to 11: BACK lit in strips
#define MAP_MENU_QUAD_BACK 19
#define MAP_MENU_OTHER_QUAD_BACK_LIT 10
#define MAP_MENU_OTHER_QUAD_BACK 39
// Each layout's tabs as the item screen's (ITEM_MENU_QUAD_TABS): the bar under them, the faces of
// Gear, Map and Items and their frames, three each.
#define MAP_MENU_QUAD_TAB_BAR 1 // to 3
#define MAP_MENU_QUAD_TABS 4 // to 6
#define MAP_MENU_QUAD_TAB_FRAMES 21 // to 29
#define MAP_MENU_OTHER_QUAD_TAB_BAR 3 // to 5
#define MAP_MENU_OTHER_QUAD_TABS 6 // to 8
#define MAP_MENU_OTHER_QUAD_TAB_FRAMES 41 // to 49
// PauseMenus_Init's call of MapMenu_Init.
#define PAUSE_MENUS_MAP_MENU_INIT_CALL 0x2F8
// MapMenu_Update's calls of Touch_InRect for BACK (4, 204, 52, 32) and the tabs, twice each: Map
// (124, 198, 72, 42), Items (200, 206, 54, 34), Gear (66, 206, 54, 34).
#define MAP_MENU_BACK_TOUCH_CALL_0 0x1D4
#define MAP_MENU_BACK_TOUCH_CALL_1 0x3C4
#define MAP_MENU_MAP_TOUCH_CALL_0 0x1FC
#define MAP_MENU_MAP_TOUCH_CALL_1 0x430
#define MAP_MENU_ITEMS_TOUCH_CALL_0 0x224
#define MAP_MENU_ITEMS_TOUCH_CALL_1 0x338
#define MAP_MENU_GEAR_TOUCH_CALL_0 0x250
#define MAP_MENU_GEAR_TOUCH_CALL_1 0x530
#define SAVE_MENU_QUAD_BACK_LIT 15
#define SAVE_MENU_QUAD_BACK 38

// The touch screen's backdrop, the brown book behind the pause screens: a model that
// TouchScreen2D_BeginLayer0 draws through its vtable's fourth entry (0x3F9680) before the screens.
// Every quad layout, cursor and screen of the menus is drawn as one of these (HudItemButtons.drawn is
// one): MenuBackdrop_Draw queues its model with its transform as the model's world matrix.
typedef struct MenuBackdrop {
    /* 0x00 */ void* vtable; // 0x4EBD60
    /* 0x04 */ char unk_04[0x4];
    /* 0x08 */ void* model; // drawn by its own vtable's third entry
    /* 0x0C */ MTX34 transform; // identity: the book spans the touch screen's x 0 to 320
    /* 0x3C */ char unk_3C[0x13C];
    /* 0x178 */ u32 flags; // MENU_BACKDROP_*
} MenuBackdrop;
#define MENU_BACKDROP_ONLY_FIRST 0x20 // drawn while gDrawnScreen is 0 alone
#define MENU_BACKDROP_ONLY_SECOND 0x40 // drawn while it is 1 alone

// The gameplay HUD (gHud).
typedef struct Hud {
    /* 0x00 */ struct PlayState* play;
    /* 0x04 */ void* layout; // the touch screen HUD's quads: 59 to 62 the magic meter, 63 on the hearts
    /* 0x08 */ char unk_08[0x0C];
    /* 0x14 */ void* itemButtons; // the layout Hud_SetItemButton draws an item's icon into
    /* 0x18 */ char unk_18[0x1C];
    /* 0x34 */ u32 state; // HUD_STATE_*
    /* 0x38 */ u32 viewPress; // View lifted, for one update: 1 look in first person, 2 leave the look (read by 0x3518BC)
    /* 0x3C */ char unk_3C[0x28];
    /* 0x64 */ u32 statusLayout; // HUD_STATUS_*: what Hud_UpdateStatusLayout last laid out
    /* 0x68 */ u32 flags; // HUD_FLAG_*
} Hud;

#define HUD_FLAG_VIEW_DIM 0x10000000 // Hud_UpdateGameplay: the view icon takes no press; Hud_UpdateDimming draws it at 0.3

#define HUD_STATE_COVERED 0 // the items, gear, map or system screen is up
#define HUD_STATE_RELEASE 1 // until the stylus is up, then HUD_STATE_GAMEPLAY
#define HUD_STATE_GAMEPLAY 2
// A button of the touch screen's bar held; lifted inside its rect its screen opens (Hud_Update 0x42E7F4).
#define HUD_STATE_ITEMS_HELD 7
#define HUD_STATE_GEAR_HELD 8
#define HUD_STATE_MAP_HELD 9
#define HUD_STATE_OCARINA_HELD 10
#define HUD_STATE_VIEW 11 // the touch screen's View held; lifted inside its rect it sets Hud.viewPress
// Those buttons' rects: Gear, Map and Items side by side, the ocarina and View in the left corners.
#define HUD_TAB_TOUCH_Y 202
#define HUD_TAB_TOUCH_WIDTH 64
#define HUD_TAB_TOUCH_HEIGHT 38
#define HUD_GEAR_TOUCH_X 64
#define HUD_MAP_TOUCH_X 128
#define HUD_ITEMS_TOUCH_X 192
#define HUD_CORNER_TOUCH_SIDE 52
#define HUD_OCARINA_TOUCH_Y 186
#define HUD_VIEW_TOUCH_Y 0

#define HUD_STATUS_PLAY 0 // hearts and the magic meter
#define HUD_STATUS_MINIGAME 1 // a shooting gallery, bowling or a timed minigame
#define HUD_STATUS_MOUNTED 2 // the six carrots where the hearts and the magic meter were
#define HORSE_BOOSTS 6

struct GameState;

typedef void (*GameStateFunc)(struct GameState* gameState);

typedef struct GameState {
    /* 0x000 */ GraphicsContext* gfxCtx;
    /* 0x004 */ GameStateFunc main;
    /* 0x008 */ GameStateFunc destroy; // "cleanup"
    /* 0x00C */ GameStateFunc init;
    /* 0x010 */ u32 size;
    /* 0x014 */ u32 buttonsHeld; // the HID pad word: bit 3 is Start, bits 12 and 13 no button of the console
    /* 0x018 */ u32 buttonsPressed; // pressed this frame
    /* 0x01C */ char unk_1C[0xB8];
    /* 0x0D4 */ TwoHeadArena tha;
    /* 0x0E4 */ GameAlloc alloc;
    /* 0x0F8 */ u32 frames;
    /* 0x0FC */ char unk_FC[0x4];
    /* 0x100 */ u8 type; // GAME_STATE_TYPE_PLAY in play (Sram_WriteSave tests it, docs/save.md)
    /* 0x101 */ u8 running;
    /* 0x102 */ char unk_102[0x2];
} GameState; // size = 0x104

#define GAME_STATE_TYPE_PLAY 3

typedef struct {
    /* 0x000 */ GameState state;
    /* 0x104 */ char unk_104[0x1F0];
    /* 0x2F4 */ u8 exit;
    /* 0x2F5 */ char unk_2F5[0x3];
} TitleContext; // size = 0x2F8

typedef struct {
    /* 0x00 */ char unk_00[0x40];
} subPlayState_5FCC; // size at least 0x40

// A screen fill faded in or out (docs/frame.md "Fades").
typedef struct {
    /* 0x0 */ u8 type;
    /* 0x1 */ u8 isDone;
    /* 0x2 */ u8 direction;
    /* 0x3 */ char unk_3;
    /* 0x4 */ u8 a; // the fill's colour, alpha first; TransitionFade_Draw skips a fill with alpha 0
    /* 0x5 */ u8 b;
    /* 0x6 */ u8 g;
    /* 0x7 */ u8 r;
    /* 0x8 */ u16 timer;
    /* 0xA */ char unk_A[0x2];
} TransitionFade; // size = 0xC

// The scene transition: its instance (a TransitionFade while `draw` is TransitionFade_Draw) and
// the instance's methods.
typedef struct {
    /* 0x000 */ union {
        TransitionFade fade;
        char data[0x1E0];
    } instanceData;
    /* 0x1E0 */ s32 type;
    /* 0x1E4 */ char unk_1E4[0x8];
    /* 0x1EC */ void* update; // void (*)(void* instance, s32 rate)
    /* 0x1F0 */ void* draw; // void (*)(void* instance, s32)
    /* 0x1F4 */ void* start; // void (*)(void* instance)
    /* 0x1F8 */ char unk_1F8[0x8];
    /* 0x200 */ void* unk_200;
    /* 0x204 */ void* isDone; // s32 (*)(void* instance)
} TransitionContext; // size = 0x208

// The loaded rooms: the current and the previous, each 0x3DC bytes, its number first and its
// models' count at +0x6, the models 0x3C apart from +0xC (Room_LightAll).
typedef struct {
    /* 0x000 */ s8 curRoomNum;
    /* 0x001 */ char unk_001[0x3DB];
    /* 0x3DC */ s8 prevRoomNum; // -1 with none
    /* 0x3DD */ char unk_3DD[0x3E3];
    /* 0x7C0 */ u16 unk_7C0;
    /* 0x7C2 */ char unk_7C2[0x796];
} RoomContext; // size 0xF58

typedef struct {
    /* 0x000 */ char unk_000[0x2E0]; // Likely tons left
} MessageContext;

// Play State (ram start: 0871E840)
// A light's settings (the N64 game's LightInfo with a point light's params; positions are floats
// here). Lights_PointNoGlowSetInfo (0x3591E4) sets them all, Lights_PointSetColorAndRadius
// (0x36E140) the colour, radius and glow (docs/frame.md "Lights").
typedef struct {
    /* 0x00 */ u8 type; // 0 a point light without glow
    /* 0x04 */ Vec3f pos;
    /* 0x10 */ u8 color[3];
    /* 0x14 */ s16 radius;
    /* 0x16 */ u8 drawGlow;
} LightInfo; // size = 0x18

// The same settings for a directional light, the sun's and the moon's in the scene's own two (docs/frame.md
// "Lights").
#define LIGHT_DIRECTIONAL 1 // LightInfo.type
typedef struct {
    /* 0x00 */ u8 type; // LIGHT_DIRECTIONAL
    /* 0x04 */ s8 dir[3];
    /* 0x07 */ u8 color[3];
} DirectionalLightInfo;

// A node of the play state's light list, from a pool of 32 (LightContext_InsertLight, 0x34FAA8).
typedef struct LightNode {
    /* 0x00 */ LightInfo* info;
    /* 0x04 */ struct LightNode* prev;
    /* 0x08 */ struct LightNode* next;
} LightNode; // size = 0xC

typedef struct {
    /* 0x00 */ LightNode* listHead; // the newest light first (LightContext_InsertLight)
} LightContext;

// A soft sprite effect (the N64 game's EffectSs): dust, bubbles, ripples and the like, kept in a
// list of those in use between sentinel records (gEffectSsActiveHead, gEffectSsActiveTail) and a
// free list (docs/frame.md "Effects"). Its update moves pos by velocity and accel and works out
// its regs for its draw; life counts down a tick.
typedef struct EffectSs {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ Vec3f velocity;
    /* 0x18 */ Vec3f accel;
    /* 0x24 */ void* update;
    /* 0x28 */ void* draw;
    /* 0x2C */ Vec3f vec; // the spawn point a bubble jitters round
    /* 0x38 */ char unk_38[0xC];
    /* 0x44 */ s16 regs[13]; // as each type's N64 rXxx names
    /* 0x5E */ u16 flags;
    /* 0x60 */ s16 life; // -1: free
    /* 0x62 */ u8 priority;
    /* 0x63 */ u8 type; // EffectSsType
    /* 0x64 */ void* model;
    /* 0x68 */ void* models;
    /* 0x6C */ char unk_6C[0x10];
    /* 0x7C */ struct EffectSs* prev;
    /* 0x80 */ struct EffectSs* next;
    /* 0x84 */ s32 index;
} EffectSs; // size = 0x88

// The soft sprite types, as the N64 game's.
typedef enum {
    /* 0x00 */ EFFECT_SS_DUST,
    /* 0x01 */ EFFECT_SS_KIRAKIRA,
    /* 0x02 */ EFFECT_SS_BOMB,
    /* 0x03 */ EFFECT_SS_BOMB2,
    /* 0x04 */ EFFECT_SS_BLAST,
    /* 0x05 */ EFFECT_SS_G_SPK,
    /* 0x06 */ EFFECT_SS_D_FIRE,
    /* 0x07 */ EFFECT_SS_BUBBLE,
    /* 0x08 */ EFFECT_SS_UNSET,
    /* 0x09 */ EFFECT_SS_G_RIPPLE,
    /* 0x0A */ EFFECT_SS_G_SPLASH,
    /* 0x0B */ EFFECT_SS_G_MAGMA,
    /* 0x0C */ EFFECT_SS_G_FIRE,
    /* 0x0D */ EFFECT_SS_LIGHTNING,
    /* 0x0E */ EFFECT_SS_DT_BUBBLE,
    /* 0x0F */ EFFECT_SS_HAHEN,
    /* 0x10 */ EFFECT_SS_STICK,
    /* 0x11 */ EFFECT_SS_SIBUKI,
    /* 0x12 */ EFFECT_SS_SIBUKI2,
    /* 0x13 */ EFFECT_SS_G_MAGMA2,
    /* 0x14 */ EFFECT_SS_STONE1,
    /* 0x15 */ EFFECT_SS_HITMARK,
    /* 0x16 */ EFFECT_SS_FHG_FLASH,
    /* 0x17 */ EFFECT_SS_K_FIRE,
    /* 0x18 */ EFFECT_SS_SOLDER_SRCH_BALL,
    /* 0x19 */ EFFECT_SS_KAKERA,
    /* 0x1A */ EFFECT_SS_ICE_PIECE,
    /* 0x1B */ EFFECT_SS_EN_ICE,
    /* 0x1C */ EFFECT_SS_FIRE_TAIL,
    /* 0x1D */ EFFECT_SS_EN_FIRE,
    /* 0x1E */ EFFECT_SS_EXTRA,
    /* 0x1F */ EFFECT_SS_FCIRCLE,
    /* 0x20 */ EFFECT_SS_DEAD_DB,
    /* 0x21 */ EFFECT_SS_DEAD_DD,
    /* 0x22 */ EFFECT_SS_DEAD_DS,
    /* 0x23 */ EFFECT_SS_DEAD_SOUND,
    /* 0x24 */ EFFECT_SS_ICE_SMOKE,
    /* 0x25 */ EFFECT_SS_TYPE_MAX
} EffectSsType;

// The regs a type's update works out for its draw, in bytes into EffectSs.regs.
#define EFFECT_SS_DUST_ALPHA (3 * 2) // rPrimColorA
#define EFFECT_SS_DUST_SCALE (9 * 2) // rScale, grown by rScaleStep a tick
#define EFFECT_SS_G_RIPPLE_RADIUS (1 * 2) // eased from its start to its end over its life (0x385DFC)
#define EFFECT_SS_G_RIPPLE_ALPHA (4 * 2) // life over lifespan

typedef struct PlayState {
    /* 0x0000 */ GameState state;
    /* 0x0104 */ s16 sceneNum;
    /* 0x0106 */ u8 sceneConfig;
    /* 0x0107 */ char unk_107[0x0009];
    /* 0x0110 */ void* sceneSegment;
    /* 0x0114 */ void* sceneZAR;
    /* 0x0118 */ ZARInfo sceneZARInfo;
    /* 0x0188 */ View view;
    /* 0x0364 */ Camera mainCamera;
    /* 0x0520 */ Camera subCameras[3];
    /* 0x0A54 */ Camera*               cameraPtrs[4];
    /* 0x0A64 */ s16                   activeCamera;
    /* 0x0A66 */ char                  unk_A66[0x000A];
    /* 0x0A70 */ LightContext          lightCtx; // its light list's head first (Actor_Draw)
    /* 0x0A74 */ char                  unk_A74[0x001C];
    /* 0x0A90 */ FrameAdvanceContext   frameAdvCtx;
    /* 0x0A98 */ CollisionContext      colCtx;
    /* 0x208C */ ActorContext          actorCtx;
    /* 0x2264 */ char                  unk_2264[0x0034];
    /* 0x2298 */ CutsceneContext       csCtx; // "demo_play"
    /* 0x2324 */ char                  unk_2324[0x057C];
    /* 0x28A0 */ MessageContext        msgCtx;
    /* 0x2B80 */ char                  unk_2B80[0x0024];
    /* 0x2BA4 */ InterfaceContext      interfaceCtx;
    /* 0x2E36 */ char                  unk_2E36[0x000A];
    /* 0x2E40 */ u8                    fishingPoleOut; // not 0: Hud_UpdateStatusLayout sets B_BUTTON_FISHING
    /* 0x2E41 */ char                  unk_2E41[0x03DB];
    /* 0x321C */ f32                   actorLightScale; // Actor_Draw scales its lights' colour bytes 8 to 10 by it
    /* 0x3220 */ char                  unk_3220[0x0051];
    /* 0x3271 */ u8                    kankyoEffectCount; // the ObjectKankyo effects drawn (64 in Kokiri Forest)
    /* 0x3272 */ char                  unk_3272[0x038E];
    /* 0x3600 */ f32                   unk_3600;
    /* 0x3604 */ char                  unk_3604[0x0454];
    /* 0x3A58 */ ObjectContext         objectCtx;
    /* 0x43DC */ char                  unk_43DC[0x0854];
    /* 0x4C30 */ RoomContext           roomCtx;
    /* 0x5B88 */ char                  unk_5B88[0x006C];
    /* 0x5BF4 */ u32                   gameplayFrames; // one a tick; Target_Draw turns the arrow by it
    /* 0x5BF8 */ char                  unk_5BF8[0x0008];
    /* 0x5C00 */ u8                    linkAgeOnLoad;
    /* 0x5C01 */ char                  unk_5C01[0x001F];
    /* 0x5C20 */ Path*                 setupPathList;
    /* 0x5C24 */ char                  unk_5C24[0x0009];
    /* 0x5C2D */ s8                    sceneLoadFlag; // "fade_direction"
    /* 0x5C2E */ char                  unk_5C2E[0x0004];
    /* 0x5C32 */ s16                   nextEntranceIndex;
    /* 0x5C34 */ char                  unk_5C34[0x0040];
    /* 0x5C74 */ s8                    shootingGalleryStatus; // 0 outside a game; in one, the shots left plus 1
    /* 0x5C75 */ s8                    bombchuBowlingStatus; // the bombchus left in a game of bowling
    /* 0x5C76 */ u8                    fadeOutTransition;
    /* 0x5C78 */ CollisionCheckContext colChkCtx;
    /* 0x5F14 */ char                  unk_5F14[0x0084];
    /* 0x5F98 */ u16                   envFlags[20];
    /* 0x5FC0 */ char                  unk_5FC0[0x8];
    /* 0x5FC8 */ void*                 modelEnv; // what Actor_Draw applies to an actor's model lights (FUN_00368704)
    /* 0x5FCC */ subPlayState_5FCC unk_5FCC;
    /* 0x600C */ char unk_600C[0x1CFC];
    /* 0x7D08 */ TransitionContext transitionCtx;
    /* 0x7F10 */ u16 transitionWait; // ticks a transition still runs for once its fill is done: the music's fade out
    /* 0x7F12 */ u8 transitionMode; // Gameplay_Draw draws transitionCtx in 3 and 0xB, or when its type is 0x38 or more
    /* 0x7F14 */ TransitionFade transitionFadeFlash;
    //TODO

    ObjectStatus* GetObjectStatus(u8 objBankIdx) {
        if ((objBankIdx < OBJECT_EXCHANGE_BANK_MAX) && (objectCtx.status[objBankIdx].unk_08 != 0)) {
            return &objectCtx.status[objBankIdx];
        } else {
            return NULL;
        }
    }

    void FUN_0037573c(void* csSegment);
    u8 GetCutsceneState();
    void SetCutsceneState(u8 csState);
} PlayState; // size = 0x5F14 TODO

extern PlayState* gPlayState; //0x0050AF34

// Gameplay_Update's tail branch to Gameplay_Draw (docs/frame.md), from the function's start.
#define GAMEPLAY_UPDATE_DRAW_CALL 0xA8
// Graph_DrawFrame's virtual call of the frame end (0x3FD27C, docs/frame.md), from its start.
#define GRAPH_DRAW_FRAME_END_CALL 0xD40

// Scene_Draw's calls of AnimPlayer_Update on the scene's material animations, from its start
// (docs/frame.md "Material animations"): the first list's, then one of two lists by
// gSaveContext +0x10 and one of two by +0x4 (the N64's nightFlag and linkAge); the list at 0x11C
// sets its frame from the time of day first.
#define SCENE_DRAW_ANIM_UPDATE_CALL 0x58
#define SCENE_DRAW_ANIM_UPDATE_CALL_A0 0x164
#define SCENE_DRAW_ANIM_UPDATE_CALL_A1 0x19C
#define SCENE_DRAW_ANIM_UPDATE_CALL_B0 0x1E0
#define SCENE_DRAW_ANIM_UPDATE_CALL_B1 0x218
// Model_Update's tail branch to AnimPlayer_Update on the model's own material animation (r0 the
// player, the model's +0xC), from its start (docs/frame.md "Material animations").
#define MODEL_UPDATE_MATERIAL_CALL 0x4C

// Target_Draw's turn of the arrow (docs/frame.md "The target arrow"), from its start: its call of
// Matrix_RotateY with the angle in radians.
#define TARGET_DRAW_ARROW_TURN_CALL 0xA6C
// The arrow's turn each tick, in binary angles.
#define TARGET_ARROW_TURN_STEP 3000

// SkelAnime_DrawOpa's call that queues the skeleton's model (r1 the SkelAnime), from its start.
#define SKELANIME_DRAW_OPA_QUEUE_CALL 0x70

// Gameplay_Draw's call of Actor_DrawAll(play, &play->actorCtx), from its start.
#define GAMEPLAY_DRAW_ACTORS_CALL 0x6EC
// Gameplay_Draw's call of the fade primitive (0x3339E8) that fills the whole touch screen, lane 6
// (docs/frame.md "Fades"), from its start.
#define GAMEPLAY_DRAW_TOUCH_FILL_CALL 0x240
// FUN_0045d018's call of the fade primitive that fills the top screen, lane 4 (docs/file_select.md
// "Its fades"), from its start.
#define SCREEN_FILL_TOP_CALL 0xBB8

// Models (docs/frame.md "Models").
// gModelSystem's model factory (a pointer), the CMB managers' owner and the model draw queue.
#define MODEL_SYSTEM_FACTORY 0x17C
#define MODEL_SYSTEM_CMB_OWNER 0x168
#define MODEL_SYSTEM_QUEUE 0x180
// A CMB manager: CMB_MANAGER_SIZE bytes, its owner at CMB_MANAGER_OWNER.
#define CMB_MANAGER_SIZE 0x48
#define CMB_MANAGER_OWNER 0x38
// The GPU address of a CMB manager's uploaded vertex arrays, the positions first.
#define CMB_MANAGER_VERTICES 0x2C
// The CMB a manager was made with, and a CMB's name, 16 bytes.
#define CMB_MANAGER_CMB 0x0
#define CMB_NAME 0x10
// A model's parts (a pointer), and in them the CMB manager they were made from.
#define MODEL_PARTS 0x4
#define MODEL_PARTS_CMB_MANAGER 0x0
// Room_Draw's call of ModelQueue_Add on each of a room's models, from its start; made when the
// model is there (blne).
#define ROOM_DRAW_QUEUE_CALL 0x7C
// The model factory: its context for a model made with `shared` set, and its vtable's create.
#define MODEL_FACTORY_SHARED_CONTEXT 0x8
#define MODEL_FACTORY_CREATE_ENTRY 0x8
// A model's world matrix, a MTX34, and its drawn flag, which every draw sets to 1 before queueing.
#define MODEL_MATRIX 0x7C
#define MODEL_DRAWN 0xAC
// A model's lights: MODEL_LIGHTS_SIZE bytes from gModelLightsAllocator, made by AutoClass1, their
// first word the factory's word at MODEL_FACTORY_LIGHTS_OWNER; byte MODEL_LIGHTS_ENV_ON is set
// before FUN_00368704 applies the scene's model environment.
#define MODEL_LIGHTS_SIZE 0x234
#define MODEL_FACTORY_LIGHTS_OWNER 0x4
#define MODEL_LIGHTS_ENV_ON 0xA

// nn::gx's command list (docs/frame.md): a buffer of PICA commands and the requests the frame end
// hands the GSP in order.
typedef struct {
    /* 0x00 */ u32 type; // the GSP GX command it becomes (docs/frame.md "Requests"), in the low byte
    /* 0x04 */ u32 args[6]; // nngx's encoding of its parameters, not the GSP command's
} GxRequest; // size = 0x1C

typedef struct {
    /* 0x00 */ u32 unk_00;
    /* 0x04 */ u32 buffer;
    /* 0x08 */ u32 bufferSize;
    /* 0x0C */ u32 usedBytes;
    /* 0x10 */ char unk_10[0x8];
    /* 0x18 */ GxRequest* requests;
    /* 0x1C */ u32 requestCapacity;
    /* 0x20 */ u32 requestCount;
    /* 0x24 */ char unk_24[0x18];
} GxCmdlist; // size = 0x3C

typedef struct {
    /* 0x00 */ char unk_00[0x9C];
    /* 0x9C */ GxCmdlist* boundCmdlist; // the list nngxBindCmdlist bound, which draws append to
} NngxState;
extern NngxState gNngxState; //0x005A6F30

typedef struct StaticContext {
    /* 0x0000 */ char unk_0[0x0E72];
    /* 0x0E72 */ u16 collisionDisplay;
    /* 0x0E74 */ char unk_E74[0x015C];
    /* 0x0FD0 */ u16 renderGeometryDisable;
    /* 0x0FD2 */ char unk_FD2[0x0602];
} StaticContext; //size 0x15D4
// _Static_assert(sizeof(StaticContext) == 0x15D4, "Static Context size");

typedef enum {
    DPM_UNK = 0,
    DPM_PLAYER = 1,
    DPM_ENEMY = 2,
    DPM_UNK3 = 3
} DynaPolyMoveFlag;

typedef struct {
    /* 0x00 */ s8  scene;
    /* 0x01 */ s8  spawn;
    /* 0x02 */ u16 field;
} EntranceInfo; // size = 0x4

typedef struct {
    /* 0x00 */ char infoFilename[0x44];
    /* 0x44 */ char filename[0x44];
    /* 0x88 */ char unk_88[0x01];
    /* 0x89 */ u8   config;
    /* 0x8A */ char unk_8A[0x02];
} Scene; // size = 0x8C

typedef struct {
    /* 0x00 */ s16 objectId;
    /* 0x02 */ u8 objectModelIdx;
    /* 0x03 */ char unk_03[0x3];
} DrawItemTableEntry;

typedef struct {
    /* 0x00 */ u8 scene;
    /* 0x01 */ u8 flags1;
    /* 0x02 */ u8 flags2;
    /* 0x03 */ u8 flags3;
} RestrictionFlags;

// Game Info aka. Static Context
// Data normally accessed through REG macros (see regs.h)
typedef struct {
    /* 0x00 */ s32  regPage;   // 1 is first page
    /* 0x04 */ s32  regGroup;  // "register" group (R, RS, RO, RP etc.)
    /* 0x08 */ s32  regCur;    // selected register within page
    /* 0x0C */ s32  dpadLast;
    /* 0x10 */ s32  repeat;
    /* 0x14 */ s16  data[REG_GROUPS * REG_PER_GROUP]; // 0xAE0 entries
} GameInfo; // size = 0x15D4

extern GameInfo* gGameInfo; //0x0051B2F4

typedef enum {
    /*  0 */ TEXT_STATE_NONE,
    /*  1 */ TEXT_STATE_DONE_HAS_NEXT,
    /*  2 */ TEXT_STATE_CLOSING,
    /*  3 */ TEXT_STATE_DONE_FADING,
    /*  4 */ TEXT_STATE_CHOICE,
    /*  5 */ TEXT_STATE_EVENT,
    /*  6 */ TEXT_STATE_DONE,
    /*  7 */ TEXT_STATE_SONG_DEMO_DONE, 
    /*  8 */ TEXT_STATE_8, 
    /*  9 */ TEXT_STATE_9, 
    /* 10 */ TEXT_STATE_AWAITING_NEXT
} TextState;

// The game's view of the gyroscope (docs/motion.md). Angles are degrees since the last reset.
typedef struct MotionState {
    /* 0x00 */ void* reader; // the SDK's GyroscopeReader, GYRO_READER_*
    /* 0x04 */ f32 pitch;
    /* 0x08 */ f32 yaw;
    /* 0x0C */ f32 roll; // always 0
    /* 0x10 */ f32 direction[3]; // pitch, yaw, roll of the reader's direction matrix
    /* 0x1C */ f32 unwrapped[3];
    /* 0x28 */ f32 previous[3];
    /* 0x34 */ f32 reference[3];
    /* 0x40 */ f32 yawScale; // 2.1: view degrees per degree of the 3DS
    /* 0x44 */ f32 pitchScale; // 1.46
    /* 0x48 */ u8 reset; // asks Motion_Update for a new reference
    /* 0x49 */ u8 resetDone; // for the frame the reference was taken
    /* 0x4A */ u8 valid;
} MotionState; // size = 0x4C

// MotionState.reader. Speeds are in units of 360 degrees a second.
#define GYRO_READER_SPEED 0x7E0 // f32[3]
#define GYRO_READER_ANGLE 0x7EC // f32[3], turns
#define GYRO_READER_DIRECTION 0x7F8 // f32[9], rows are the 3DS's axes
#define GYRO_READER_ZERO_PLAY_ON 0x854 // u8
#define GYRO_READER_ZERO_DRIFT_ON 0x855 // u8
#define GYRO_READER_REVISE_ON 0x856 // u8: the accelerometer pulls the direction toward gravity
#define GYRO_READER_ZERO_PLAY 0x858 // f32
#define GYRO_READER_DRIFT_RADIUS 0x85C // f32: samples this near the newest are averaged with it; negative, none is
#define GYRO_READER_SCALE 0x888 // f64[3]: the HID sample times this, rounded, is the reader's raw unit
#define GYRO_READER_DRIFT_BIAS 0x8A0 // f32[3], raw units
#define GYRO_READER_HISTORY_INDEX 0x8AC // u32: the next of its 256 kept samples; ReadLocal moves it by what it read

#define gStaticContext (*(StaticContext*)0x08080010)
#define gObjectTable ((ObjectFile*)0x53CCF4)
#define gEntranceTable ((EntranceInfo*)0x543BB8)
#define gItemUsabilityTable ((u8*)0x506C58)
#define gDungeonSceneTable ((Scene*)0x4DC400)
#define gMQDungeonSceneTable ((Scene*)0x4DCBA8)
#define gSceneTable ((Scene*)0x545484)
#define gRandInt (*(u32*)0x50C0C4)
#define gRandFloat (*(f32*)0x50C0C8)
#define gDrawItemTable ((DrawItemTableEntry*)0x4D88C8)
#define gRestrictionFlags ((RestrictionFlags*)0x539DC4)
#define PLAYER ((Player*)play->actorCtx.actorList[ACTORCAT_PLAYER].first)

#endif //_Z3D_H_
