#pragma once
#include "Motion/Force.h"
#include "Ground/Survey.h"

namespace Demi
{
// One terminal impulse is recorded on the killing edge. Poses, marks and
// sound all read it. No dead character participates in spacing or pursuit.
enum class LastForce : uint8_t { Fold,Slice,Launch,Crush,Burst };
struct GroundFall
{
    V contact{},vector{},away{},travel{};
    V drop{},wood{};
    float apex=0,fallAt=0,turn=0,shock=0,wait=0,rate=1;
    float holdFor=7,variation=0,spin=0;
    int signature=0;
    LastForce force=LastForce::Fold;
    bool mortal=false,cut=false;
    static LastForce style(Action a)
    {
        if(a==Action::HeroCharge||a==Action::HeroStormHammer)return LastForce::Launch;
        if(a==Action::HeroExecutioner)return LastForce::Crush;
        if(a==Action::HeroHeroicLeap)return LastForce::Burst;
        if(a==Action::HeroReapingCircle||a==Action::HeroBladestorm||a==Action::HeroCrosscut)return LastForce::Slice;
        return LastForce::Fold;
    }
    void choose(const Survey& land,Root body,V from,V point,V velocity,V recoil,
                float altitude,Action action,bool animal,bool critical,int stamp)
    {
        signature=stamp;
        variation=Rule::Die(unsigned(stamp)*811u+231u);
        force=style(action);
        cut=Basic(action)||force==LastForce::Slice||force==LastForce::Crush;
        const bool lift=force==LastForce::Burst||force==LastForce::Launch;
        const bool heavy=force==LastForce::Crush;
        const float gain=(critical?1.173f:1.f)*(.935f+.123f*variation);
        shock=Sat((lift?.91f:heavy?.992f:cut?.758f:.493f)*gain);
        V lateral=(body.pos-from).flat().unit();
        if(lateral.sq()<.5f)lateral=-body.dir;
        vector=velocity.sq()>.031f?velocity.unit():recoil.unit();
        if(vector.sq()<.1f)vector=lateral;
        const float over=Clamp((point.z-body.pos.z-altitude)/body.size,.29f,animal?.977f:1.57f);
        contact=body.pos+Up*(over*body.size+altitude)+(point-body.pos).flat()*.73f;
        if((point-body.pos).flat().sq()>3.4f)contact=body.pos+Up*(over*body.size+altitude);
        const V across=vector.flat().unit();
        const float tangent=lift?.15f:heavy?.18f:force==LastForce::Slice?.63f:.37f;
        away=(lateral+across*tangent).unit();
        if(away.sq()<.5f)away=lateral;
        const float side=body.dir.right().dot(away)+.37f*body.dir.right().dot(vector);
        const float sign=std::abs(side)>.056f?(side<0?-1.f:1.f):(variation<.5f?-1.f:1.f);
        const float distance=force==LastForce::Launch?2.04f:force==LastForce::Burst?1.52f:
                             heavy?.29f:force==LastForce::Slice?1.07f:.47f;
        const float depth=distance*gain*(animal?.955f:1.f);
        const V end=land.halt(body.pos,body.pos+away*depth);
        travel=end-body.pos;
        const float room=Sat(travel.flat().len()/depth);
        turn=sign*(lift?.97f:heavy?.213f:cut?.652f:.286f)*(.653f+variation*.527f)*(.39f+.61f*room);
        apex=(force==LastForce::Launch?.58f:force==LastForce::Burst?.81f:heavy?.012f:cut?.12f:.062f)
            *gain*(.64f+.36f*room);
        const float up=std::sqrt(29.4f*apex);
        const float flight=(up+std::sqrt(up*up+29.4f*altitude))/14.7f;
        wait=heavy?.046f:lift?.025f:.017f;
        fallAt=wait+(std::max)(flight,(animal?.277f:.432f)+.041f*variation);
        rate=(animal?1.108f:.996f)*(heavy?1.28f:lift?.988f:1.079f)*(.968f+.091f*variation);
        holdFor=(animal?7.69f:6.18f)+1.73f*variation;
        // The axe skids to a separate spot. Keep its center of mass over
        // the landing patch even when the blow carries the body to a bank.
        spin=sign*(1.73f+variation*1.64f);
        wood=YawBy(away,sign*(.43f+.8f*variation));
        drop=land.halt(body.pos,end+wood*(.89f+variation*.51f));
        mortal=true;
    }
    float residue(float t)const{return 1-Ease(holdFor,holdFor+1.285f,t);}
    float life(float t)const{return (std::max)(0.f,t-wait);}
    float jump(float t,float altitude)const
    {
        const float u=Ramp(wait,fallAt,t);
        const float bounce=Ramp(fallAt,fallAt+.163f,t);
        return altitude*(1-u)+4.f*apex*u*(1-u)+.294f*bounce*(1-bounce)*(std::min)(1.f,apex*2.1f);
    }
    Root pose(const Survey& land,Root source,float age,float altitude)const
    {
        float p=Ramp(wait,fallAt+.162f,age);
        const float s=p*(1.86f-.86f*p);
        source.pos=land.project(source.pos+travel*s)+Up*jump(age,altitude);
        source.dir=YawBy(source.dir,turn*Ease(wait,fallAt+.139f,age));
        return source;
    }
};
}
