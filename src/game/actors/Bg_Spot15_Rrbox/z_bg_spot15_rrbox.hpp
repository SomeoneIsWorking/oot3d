#ifndef _Z_BG_SPOT15_RRBOX_H_
#define _Z_BG_SPOT15_RRBOX_H_

#include "global.hpp"

struct BgSpot15Rrbox;

typedef void (*BgSpot15RrboxActionFunc)(struct BgSpot15Rrbox*, struct PlayState*);

// Frames before the next push, set as one ends.
#define RRBOX_PUSH_PAUSE 15

typedef struct BgSpot15Rrbox {
    /* 0x0000 */ DynaPolyActor dyna;
    /* 0x01BC */ BgSpot15RrboxActionFunc actionFunc;
    /* 0x01C0 */ s16 timer; // a new push waits for 0
    /* 0x01C2 */ char unk_1C2[0x2];
    /* 0x01C4 */ f32 yawSin;
    /* 0x01C8 */ f32 yawCos;
    /* 0x01CC */ f32 pushSpeed;
    /* 0x01D0 */ f32 pushDist;
    /* 0x01D4 */ f32 direction; // pushForce as the push began: above 0 a push, below a pull
    /* 0x01D8 */ s32 floorBgId;
    /* 0x01DC */ char unk_1DC[0x4];
} BgSpot15Rrbox; // size = 0x1E0

extern ActorInit Bg_Spot15_Rrbox_InitVars;

#endif
