#pragma once
#include "Simulation/Fight.h"
#include "Audio/DEAmbience.h"

namespace DEPlay
{
struct FSoundscape
{
    float Birds=1.63f,Breath=2.41f,Talk=0,Steps=0,Damage=0,Search=0,Volume=.31f,Pan=.58f;
    int32 Note=0,Total=0,Dropped=0;
    bool Music=true,Effects=true;
    void Reset(ADEAmbience* Mixer);
    void Tick(const Demi::Fight& Battle,ADEAmbience* Mixer,float Delta,bool Paused);
    void Play(ADEAmbience* Mixer,const Demi::Fight& Battle,const Demi::Notice& N);
};
}
