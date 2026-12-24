#pragma once
#include "Motion/SweptContact.h"

namespace Demi
{
namespace Jump
{
inline constexpr float Push=.1f, Land=2/3.f, End=.86f, Height=.735f;
inline float height(float time)
{
    const float t=Ramp(Push,Land,time);
    return 4*Height*t*(1-t);
}
inline float weight(float time){return Ease(0,.081f,time)*(1-Ease(Land+.044f,End,time));}
inline bool air(float time){return time>Push+.000001f&&time<Land-.000001f;}
}

inline Body Standing(Root pose)
{
    V low=pose.point({.014f,0,.577f});
    if(pose.size>1.95f)
    {
        // The long lower extension is an actual target, right down to the boot plates.
        float lower=Ease(1.95f,2.9f,pose.size);
        low=Mix(low,pose.point({.014f*.24f,0,.7f/pose.size}),lower);
    }
    return {low,pose.point({.105f,0,1.484f}),pose.size*.326f};
}
inline Body Blend(Body a,Body b,float u)
{
    return {Mix(a.low,b.low,u),Mix(a.high,b.high,u),Mix(a.radius,b.radius,u)};
}
inline bool SameSide(V attacker,V center,V front,float aperture=0)
{
    return (attacker-center).flat().unit().dot(front)>=aperture;
}
inline V Facing(V dir,V goal,float maxYaw)
{
    return goal.flat().sq()<.00001f ? dir:YawBy(dir,Clamp(AngleDelta(dir.yaw(),goal.yaw()),-maxYaw,maxYaw)).flat().unit();
}
}
