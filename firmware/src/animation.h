// Animation: gepixelte Münchner S-Bahn mit Liebesbotschaft fährt über das Display
#pragma once
#include <TFT_eSPI.h>

// Blockiert für ANIM_DURATION_MS. `caption` erscheint klein über dem Zug (darf "" sein).
// leftToRight = true: Richtung München (Lok rechts), false: Richtung Starnberg (Lok links)
void animationRun(TFT_eSPI &tft, const char *caption, bool night, bool leftToRight);
