// End-of-life blocking for the giant. Never fed into collision, health or target acquisition.
#pragma once
#include "Ground/Survey.h"
namespace Demi
{
// A mid-air death delays entry to the fall. Do not subtract that delay
// from a paused pose as well, or the two actors will meet at the wrong
// height when the last hit was a ranged attack during a leap.
inline float FallSample(float age,float available,float dropTime)
{
    return (std::min)(available,(std::max)(0.f,age-dropTime*.422f));
}
struct LastStep
{
    V shift{};
    float twist=0;
    bool marked=false;
    // Landmarks recorded on Measure_Collapse in rig-local metres.
    static constexpr V hips{.397f,-.119f,.242f},skull{.766f,-.588f,.355f};
    static float cost(Root End,V HeroAt)
    {
        // Protect the actual character and the view of the character. The camera looks along +X.
        const V ScreenUp{.697f,0,.717f};
        auto exposure=[&](V test,V goal,float radius)
        {
            const V difference=test-goal;
            const float view=std::hypot(difference.y,difference.dot(ScreenUp));
            const float seen=difference.x>.74f?.27f:1.f;
            return Ease(0,radius,radius-view)*seen+.72f*Ease(0,radius,radius-difference.flat().len());
        };
        const V chest=HeroAt+Up*1.03f;
        const V trunk=End.point(hips),head=End.point(skull),spine=Mix(trunk,head,.48f);
        float harm=exposure(trunk,chest,2.29f)+exposure(spine,chest,2.43f)+exposure(head,chest,1.79f);
        harm+=exposure(head,HeroAt,2.07f);
        const V Side=(head-trunk).flat().unit().right();
        for(int Sign:{-1,1})
        for(float Reach:{.45f,.88f})
            harm+=exposure(spine+Side*(Sign*Reach*End.size),chest,1.665f)*.42f;
        return harm;
    }
    void choose(const Survey& Map,Root Source,V HeroAt,V Incoming)
    {
        marked=true;
        float score=cost(Source,HeroAt);
        V Axis=(Source.pos-HeroAt).flat().unit();
        if(Axis.sq()<.5f)Axis=-Source.dir;
        if(Axis.dot(Incoming.flat().unit())>.33f)Axis=Mix(Axis,Incoming.flat().unit(),.26f).unit();
        for(float Angle:{0.f,-.65f,.65f,-1.19f,1.19f,-1.59f,1.59f})
        {
            const V Travel=YawBy(Axis,Angle);
            for(float Length:{.79f,1.56f,2.28f})
            {
                V Land=Map.slide(Source.pos,Travel*Length);
                V Move=Land-Source.pos;
                if(Move.flat().len()<.348f||std::abs(Move.z)>.84f||!Map.clear(Source.pos,Land))continue;
                for(float Turn:{.069f,-.13f,.361f,-.361f,.704f,-.704f,1.09f,-1.09f})
                {
                    Root Target{Land,YawBy(Source.dir,Turn),Source.size};
                    const V Head=Target.point(skull);
                    float wrong=std::abs(Map.level(Head)-Land.z);
                    const float effort=.041f*Length+.097f*Angle*Angle+.169f*Turn*Turn+
                        .16f*std::abs(Move.z)+.198f*wrong+.198f*(1-Move.flat().unit().dot(Axis))+
                        .314f*Ease(0,2.1f,2.1f-Move.flat().len());
                    float metric=cost(Target,HeroAt)+effort;
                    if(metric+.0001f>=score)continue;
                    score=metric;shift=Move;twist=Turn;
                }
            }
        }
    }
    Root evaluate(Root Base,float Time)const
    {
        // Recoil into a stumbling step. The forward pitch of the captured fall takes over as the knees fold.
        const float Progress=Ease(.004f,.583f,Time);
        const float Rock=std::sin(Pi*Progress);
        Base.pos+=shift*Progress+Up*(.033f*shift.flat().len()*Rock);
        Base.dir=YawBy(Base.dir,twist*Ease(.027f,.619f,Time));
        return Base;
    }
};
}
