#pragma once
#include "Motion/EdgeTracks.h"

namespace Demi::Haft
{
// 0..11 wrist and elbow unit vectors, 12 and 13 chest travel and turn,
// 14..16 offset scaled to a 20 cm range, enabled only outside contact.
// 17..20 protraction and depression of each shoulder. Both weapon and
// arms use the same packed authoring table.
struct FArmKey {std::uint16_t Time;std::int8_t Value[21];};
struct FArmClip {const char* Key;const char* Sequence;int First,Count;};
#include "Motion/AxeBends.inl"
struct ArmSample
{
    int a,b;
    float weight;
    ArmSample(const FArmClip& clip,float phase)
    {
        a=clip.First;b=a+clip.Count-1;
        const float time=Sat(phase)*65535.f;
        while(b-a>1)
        {
            const int mid=(a+b)/2;
            if(ArmPath[mid].Time<=time)a=mid;else b=mid;
        }
        weight=Ramp(ArmPath[a].Time,ArmPath[b].Time,time);
    }
    float read(int channel)const
    {
        return Mix(float(ArmPath[a].Value[channel]),float(ArmPath[b].Value[channel]),weight)/127.f;
    }
    V vec(int k)const{return {read(k),read(k+1),read(k+2)};}
};
inline V pocket(const Track& clip,float seconds)
{
    if(seconds>=clip.time.open-.001f&&seconds<=clip.time.shut+.001f)return {};
    for(const auto& item:ArmClips)if(clip.key==item.Key)
        return ArmSample(item,seconds/clip.time.length).vec(14)*.20f;
    return {};
}
}
