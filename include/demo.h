#ifndef GUARD_DEMO_H
#define GUARD_DEMO_H

#include "script.h"

void PlayAnimationIfNotRunning(u16 arg0);
void DestroyAnimationIfRunning(u16 arg0);
void FadeOutObj_Unity(struct ScriptContext * scriptCtx, u16 arg1);
void FadeInObj_Unity(struct ScriptContext * scriptCtx, u16 arg1);

#endif//GUARD_DEMO_H
