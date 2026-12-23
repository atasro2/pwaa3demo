#ifndef GUARD_UTILS_H
#define GUARD_UTILS_H

#include "case_data.h"

struct Point 
{
    /* +0x00 */ u16 x;
    /* +0x02 */ u16 y;
};

struct PointS16 {
    s16 x;
    s16 y;
};

struct Point4 // shamelessly stolen from unity
{
    /* +0x00 */ struct Point points[4];
};

struct Rect
{
    /* +0x00 */ s16 x;
    /* +0x02 */ s16 y;
    /* +0x04 */ s16 w;
    /* +0x06 */ s16 h;
};

extern const s16 gSineTable[256+64];

#define _Sin( a ) (gSineTable[(a)])
#define _Cos( a ) (gSineTable[(a)+64])

s32 HighResolutionCosine(u16); // cos 4x res
s32 HighResolutionSine(u16); // sin 4x res

// Converts a number to Q8.8 fixed-point format
#define Q_8_8(n) ((s16)((n) * 256))

void MoveSpritesToOAM(void);
bool32 CheckPointInArea(const struct Point * point, const struct Point4 * area);
bool32 CheckRectCollisionWithArea(const struct Rect * rect, const struct Point4 * area);
s16 fix_mul(s16 a, s16 b);
s16 fix_div(s16 a, s16 b);
s16 fix_inverse(s16 b);
u8 Random(void);
void ChangeFlag(u32, u32, bool32);
bool32 GetFlag(u32 arg0, u32 arg1);

extern const u8 gUnknown_080253F8[8];
extern const u8 gUnknown_08025400[16];
extern const struct CourtPresentData gUnknown_08025410;
extern const struct CourtPresentData gUnknown_08025418;
extern const struct CourtPresentData gUnknown_08025420;
extern const struct CourtPresentData gUnknown_08025428;

extern const s16 gHighResolutionSineRising[0x400];
extern const s16 gHighResolutionSineFalling[0x400];


#endif//GUARD_UTILS_H