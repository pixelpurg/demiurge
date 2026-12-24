#pragma once
#include "EdgeTracks.h"

namespace Demi::Flight
{
// Same physical offsets from the grip for the support socket and the swept projectile.
// The hook is measured to the tip. The center of mass of the steel head leads the hammer.
constexpr float Claw=.175f, Neck=.263f, Spin=26.f;
inline V release(V palm,V forward,bool hook)
{
    return palm+(hook?forward*Claw:Up*Neck);
}
struct FrameOfIron
{
    V center,handle,along,across;
};
inline FrameOfIron drawn(V palm,V facing,float until,float scale)
{
    // A short counter-swing, then unwind into a forward turn. Position and
    // angular velocity meet the free-flight solution exactly at release.
    float roll=-Spin*until/(1.f+until*12.f);
    V axis=facing*std::sin(roll)+Up*std::cos(roll);
    V side=facing.right();
    return {palm+axis*(Neck*scale),axis,side.cross(axis),side};
}
inline FrameOfIron tumbling(V center,V facing,float age)
{
    V axis=facing*std::sin(Spin*age)+Up*std::cos(Spin*age);
    V side=facing.right();
    return {center,axis,side.cross(axis),side};
}
inline V bow(V from,V span,float u,float slack)
{
    return from+span*u-Up*(4.f*u*(1.f-u)*slack);
}
}
