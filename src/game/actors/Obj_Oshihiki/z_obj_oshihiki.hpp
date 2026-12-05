#ifndef _Z_OBJ_OSHIHIKI_H_
#define _Z_OBJ_OSHIHIKI_H_

#include "global.hpp"

struct ObjOshihiki;

typedef void (*ObjOshihikiActionFunc)(struct ObjOshihiki*, struct PlayState*);

// ObjOshihiki.stateFlags
#define PUSHBLOCK_SETUP_ON_SCENE 0x2
#define PUSHBLOCK_ON_ACTOR 0x4
#define PUSHBLOCK_SETUP_ON_ACTOR 0x8
#define PUSHBLOCK_PUSH 0x10
#define PUSHBLOCK_SETUP_PUSH 0x20
#define PUSHBLOCK_SETUP_FALL 0x80

// ObjOshihiki_Push's pace: speed gained a frame, top speed, one push's length, frames before the next.
#define PUSHBLOCK_PUSH_ACCEL 0.5f
#define PUSHBLOCK_PUSH_SPEED 2.0f
#define PUSHBLOCK_PUSH_DISTANCE 20.0f
#define PUSHBLOCK_PUSH_PAUSE 15

// Audio_PlayActorSound2's sounds: the block stopping against a wall, and sliding.
#define PUSHBLOCK_SFX_BOUND 0x0100018C
#define PUSHBLOCK_SFX_SLIDE 0x01000161

typedef struct ObjOshihiki {
    /* 0x0000 */ DynaPolyActor dyna;
    /* 0x01BC */ ObjOshihikiActionFunc actionFunc;
    /* 0x01C0 */ char unk_1C0[0x4];
    /* 0x01C4 */ u16 stateFlags;
    /* 0x01C6 */ s16 timer; // a new push waits for 0; set to PUSHBLOCK_PUSH_PAUSE as one ends
    /* 0x01C8 */ f32 yawSin;
    /* 0x01CC */ f32 yawCos;
    /* 0x01D0 */ f32 pushSpeed;
    /* 0x01D4 */ f32 pushDist;
    /* 0x01D8 */ f32 direction; // pushForce as the push began: above 0 a push, below a pull
    /* 0x01DC */ char unk_1DC[0x14];
    /* 0x01F0 */ s32 floorBgIds[5];
    /* 0x0204 */ CollisionPoly* floorPolys[5];
    /* 0x0218 */ f32 floorHeights[5];
    /* 0x022C */ s16 highestFloor;
    /* 0x022E */ u8 cantMove;
    /* 0x022F */ char unk_22F[0x1];
} ObjOshihiki; // size = 0x230

extern ActorInit Obj_Oshihiki_InitVars;

#endif
