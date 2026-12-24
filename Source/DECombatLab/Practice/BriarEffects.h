#pragma once
#include "Practice/Illumination.h"

namespace DEPlay
{
struct FBriarEffects
{
    FLightshow& L;
    // The call and its afterimage share one set of sites and a continuous clock.
    void Call(float Fraction);
    void Thorns(V At,int Site,float Age);
    void FlareHand(float Fraction);
    void Mend(float Age,int Seed);
    void Shed(V At,float Age,int Seed,bool Winged);
};
}
