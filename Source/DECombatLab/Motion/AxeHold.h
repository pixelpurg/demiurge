#pragma once
#include "Motion/Hands.h"
#include "Motion/AxeGuides.h"

namespace Demi::Haft
{
// A stagger can interrupt a full turn. Interpolating the handle along a
// chord would bring both fists through the breastplate half way back.
inline void recover(Mount& value,const Mount& from,const Mount& to,float alpha)
{
    if(alpha<=0.f||alpha>=1.f)return;
    auto center=[](const Mount& m){return (m.palm()+m.pommel(true))*.5f;};
    const V a=center(from),b=center(to),mid=center(value);
    const float r=a.flat().len(),s=b.flat().len();
    if(r<.09f||s<.09f)return;
    const float yaw=a.yaw()+AngleDelta(a.yaw(),b.yaw())*alpha;
    const float radius=Mix(r,s,alpha)+.031f*4.f*alpha*(1.f-alpha);
    value.center+=Face(yaw)*radius-mid.flat();
}
// Open the support grip after a cancelled low swing has cleared the
// ribs. Moving the rear glove on the wrap does not move either blade.
inline void returnFromLowGuard(Mount& pose,const Mount& from,const Mount& to,float t)
{
    if(t<=0.f||t>=1.f||from.axeSpan>=to.axeSpan)return;
    const float low=1.f-Ease(.35f,.84f,from.palm().z);
    const float closed=Ease(.7f,1.f,from.grip)*Ease(.7f,1.f,to.grip);
    const float delay=low*closed*Ease(.03f,.16f,to.axeSpan-from.axeSpan);
    const float opening=Mix(from.axeSpan,to.axeSpan,t*t*t);
    pose.axeSpan=Mix(pose.axeSpan,opening,delay);
}
// The animated mounting data carries the position of the front palm.
// A wider stance is only applied off the active blade and release windows.
inline float relax(const Track& clip,float t)
{
    const auto& w=clip.time;
    const float start=(std::min)(w.open-.031f,.213f);
    const float stop=(std::max)(w.shut+.041f,w.length-.226f);
    return (start>.05f?1.f-Ease(.012f,start,t):0.f)+(stop<w.length-.032f?Ease(stop,w.length-.014f,t):0.f);
}
inline void rest(Mount& grip,float k)
{
    if(k<=0.f)return;
    const V ready{.698f,-.026f,1.205f};
    const V path=grip.center-V{.54f,.156f,1.079f};
    const float delta=k*23.f*Pi/180.f;
    grip.forward=YawBy(grip.forward,delta);
    grip.side=YawBy(grip.side,delta);
    grip.center=Mix(grip.center,ready+path*.73f+grip.forward*.0155f,k);
    grip.slide=Mix(grip.slide,.19f,k);
    grip.axeSpan=Mix(grip.axeSpan,.411f,k);
}
inline void limit(Mount& grip)
{
    if(grip.slide>.43f)
    {
        float d=(grip.slide-.43f)/.06f;
        grip.slide=.43f+.06f*d/std::sqrt(1.f+d*d);
    }
}

struct GripKnot{float phase,main,spacing;};
struct GripTable{const char* key;int first,count;};
#include "Motion/AxeStations.inl"

inline void stations(Mount& grip,const Track& clip,float t,bool useRoom=true)
{
    rest(grip,relax(clip,t));
    if(useRoom)grip.center+=pocket(clip,t);
    for(const auto& fit:Grips)if(clip.key==fit.key)
    {
        const float phase=Sat(t/clip.time.length);
        int a=fit.first,b=a+fit.count-1;
        while(a+1<b)
        {
            const int mid=(a+b)/2;
            if(Spacing[mid].phase<=phase)a=mid;
            else b=mid;
        }
        const GripKnot& l=Spacing[a];
        const GripKnot& r=Spacing[b];
        const float alpha=Ramp(l.phase,r.phase,phase);
        grip.slide=Mix(l.main,r.main,alpha);
        grip.axeSpan=Mix(l.spacing,r.spacing,alpha);
        return;
    }
    limit(grip);
}
}
