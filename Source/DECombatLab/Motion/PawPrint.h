#pragma once
#include "Motion/EdgeTracks.h"

namespace Demi
{
// A soft constraint at the loaded skin of the pad, after the forearm has
// rolled on a bank. It only corrects the residual left by the joint target.
struct PawPrint
{
    V last{},adjustment{};
    float above=1;
    V pin(V wanted,float height,const Root& body,float dt,int leg)
    {
        const V projected=body.point(wanted);
        const V miss=(last-projected).flat()/body.size;
        const bool back=leg>=2;
        const float reach=back?.119f:.137f;
        const float u=miss.len();
        if(dt>.00001f)
        {
            float pressure=(1-Ease(.011f,.038f,above))*(1-Ease(.012f,.056f,height));
            float release=Ease(.51f*reach,reach,u);
            float influence=pressure*(1-.32f*release);
            if(dt>.0834f||u>.62f)adjustment={};
            else
            {
                V free=adjustment*std::exp(-dt*26.f);
                V hold=miss*(u>reach?reach/u:1.f);
                adjustment=Mix(free,hold,influence);
            }
        }
        float roll=Ease(.62f*reach,1.12f*reach,u)*(1-Ease(.009f,.064f,height));
        roll*=Ease(.026f,.056f,adjustment.len());
        // Lift before releasing a sliding anchor. Front and rear pairs are
        // never pulled mechanically through the center line on a pivot.
        V target=wanted+YawBy(adjustment,V{body.dir.x,-body.dir.y,0});
        float sign=(leg&1)?1.f:-1.f;
        target.y=sign*Clamp(target.y*sign,.052f,back?.408f:.352f);
        target.z+=roll*(back?.038f:.046f);
        return target-wanted;
    }
};
}
