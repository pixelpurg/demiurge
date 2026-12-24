#pragma once
#include "Motion/Force.h"

// The preview and the resolved strike must agree even when the camera is behind the attacker.
namespace Demi::Rule
{
constexpr float RushLead=1.1f,RayHalf=.43f,RayReach=18.f;
// Forward distance to the coal in the planted double bit, in metres on the
// unscaled skeleton. Only the *rays* move after the weapon is anchored.
constexpr float AxePost=.833f;
constexpr float WaveLead=1.09f,WavePace=8.f,WaveSeconds=4.25f,WaveMargin=.165f;
inline V WaveCourse(V Heading,int Branch){return YawBy(Heading,Branch==0?0:Branch==1?-.558505f:.558505f);}
inline float WaveWidth(int Branch){return Branch?ForkLine:MainLine;}
}
