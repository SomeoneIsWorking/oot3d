#ifndef _Z_EN_BOX_H_
#define _Z_EN_BOX_H_

#include "global.hpp"

struct EnBox;

typedef void (*EnBoxActionFunc)(struct EnBox*, PlayState*);

// EnBox.openStep: the player's opening sets it; EnBox_Open then counts it to +-EN_BOX_OPEN_STEPS.
#define EN_BOX_OPEN_SLOW 1 // a new item: the long opening, light and fanfare
#define EN_BOX_OPEN_KICK -1 // the short kick
#define EN_BOX_OPEN_STEPS 120

typedef struct EnBox {
    /* 0x0000 */ Actor actor;
    /* 0x01A4 */ char unk_1A4[0xA8];
    /* 0x024C */ EnBoxActionFunc actionFunc;
    /* 0x0250 */ char unk_250[0x13C];
    /* 0x038C */ s16 openStep; // EN_BOX_OPEN_*; 0 until opened (N64 unk_1F4)
    /* 0x038E */ u8 movementFlags;
    /* 0x038F */ u8 alpha;
    /* 0x0390 */ char unk_390[0x1];
    /* 0x0391 */ u8 type; // params >> 12
    /* 0x0392 */ char unk_392[0x6];
} EnBox; // size = 0x398

extern ActorInit En_Box_InitVars;

#endif
