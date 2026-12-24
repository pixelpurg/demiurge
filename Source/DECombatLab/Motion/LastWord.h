#pragma once
#include "Motion/Force.h"
#include "Ground/Survey.h"

namespace Demi
{
// The fatal exchange is resolved before this starts. Nothing in this clock
// owns damage, aggro, cooldowns or an actor's life. Copied with replay state.
struct LastWord
{
    static constexpr float Ready=.145f,Wait=3.16f,Brace=.553f;
    static constexpr float Cast=.235f,Catch=.46f,Haul=.727f,Contact=1.361f;
    static constexpr float Arrest=.092f,Land=1.941f,Return=2.884f;
    static constexpr float Yield=.49f;
    Root victim{},attacker{};
    V face{},side{},ground{},launch{},exit{},crown{},approach{},stance{};
    float clock=0,start=-1,lift=0;
    bool enabled=false,done=false;
    bool running()const{return enabled&&!done;}
    bool chosen()const{return start>=0;}
    bool offering()const{return running()&&!chosen()&&clock>=Ready&&clock<Wait;}
    float action()const{return chosen()?clock-start:-1;}
    float gap()const{return (attacker.pos-victim.pos).flat().len();}
    float progress()const{return Sat((Wait-clock)/(Wait-Ready));}
    float released()const{return chosen()?action()-Contact-Arrest:clock-Wait;}
    float collapse(float age)const
    {
        if(!enabled)return age;
        const float run=chosen()?start+Contact+Arrest:Wait;
        return (std::min)(age,Yield)+(std::max)(age-run,0.f);
    }
    float weight()const
    {
        return Ease(.09f,.59f,clock)*(1-Ease(.078f,.31f,released()));
    }
    float poseTime()const
    {
        const float t=action();
        if(t<Contact)return t;
        return t-(std::min)(t-Contact,Arrest);
    }
    void prepare(const Survey& land,Root player,Root lord,float height);
    V place(const Survey& land,float t)const
    {
        const float tug=Ease(Haul-.023f,Contact-.016f,t);
        const V ready=Mix(attacker.pos,stance,Ease(.093f,Haul-.046f,t));
        V point=Mix(ready,launch,tug);
        point=Mix(point,ground,Ease(Contact-.022f,Land+.018f,t));
        point=Mix(point,exit,Ease(Land,Land+.356f,t));
        return land.project(point);
    }
    float flight(float t)const;
    V wound()const;
    V antler()const{return wound()-side*.397f+Up*.766f;}
};
}
