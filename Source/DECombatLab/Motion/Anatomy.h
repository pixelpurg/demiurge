#pragma once
#include "Motion/Footing.h"
#include "Motion/BladeWake.h"
#include "Motion/Force.h"
#include "Ground/Survey.h"

namespace Demi
{
struct Separation
{
    float stance=1.59f,land=1.48f,close=1.255f,body=1;
};
inline constexpr Separation GuardGap{},HartGap{1.94f,1.94f,1.94f,1},EchoGap{1.42f,1.28f,1.255f,1},WolfGap{1.29f,1.21f,1.03f,1.073f};
inline float Grade(Action a,const Timing& time,float t,float adjustment)
{
    if(adjustment==0||(a!=Action::HartLowSweep&&a!=Action::GuardReap))return 0;
    return adjustment*Ease(.04f,time.open-.043f,t)*(1-Ease(time.shut+.018f,time.length,t));
}
// One short interval, evaluated at the same temporal fraction for attacker and receiver.
// The roots already carry the aerial displacement. Feet and jaw positions are local to them.
struct Travel
{
    Root a{},b{};
    Action motion=Action::Still;
    float start=0,end=0,grade=0;
    bool wolf=false,giant=false;
    Root at(float u)const{return Between(a,b,Sat(u));}
    float clock(float u)const{return Mix(start,end,Sat(u));}
    float portion(float now)const{return Ramp(start,end,now);}
    Frame pose(const Ledger& motions,float u)const
    {
        Root base=at(u);
        const auto key=motion==Action::Still&&wolf?Action::WolfSnap:motion;
        if(key==Action::Still)
        {
            Body standing=Standing(base);
            return {{base.pos,base.pos,standing.low,standing.high},{},{},{}};
        }
        const auto& tr=motions[key];
        float t=motion==Action::Still?0:clock(u);
        Frame f=tr.at(t).world(base);
        float offset=Grade(motion,tr.time,t,grade);
        f.grip.z+=offset;f.end.z+=offset;f.chest.z+=offset;f.waist.z+=offset;
        if(giant)
        {
            f.waist=Mix(base.pos,f.waist,.24f);
            f.waist.z=base.pos.z+.7f;
        }
        return f;
    }
    Body target(const Ledger& motions,float u)const
    {
        Frame f=pose(motions,u);
        return {f.waist,f.chest,.326f*Mix(a.size,b.size,Sat(u))*(wolf?WolfGap.body:1.f)};
    }
};
inline bool GroundClear(const Survey& map,V a,V b)
{
    return map.clear(a,b,42.f);
}
inline bool BladePath(const Survey& map,V base,V hand,V point,bool blade)
{
    if(!blade)return true;
    return GroundClear(map,base,hand)&&GroundClear(map,hand,point);
}

struct Stroke
{
    const Library& curves;
    const Ledger& motions;
    const Survey& land;
    bool meet(const Travel& src,const Travel& dst,int pass,Contact& out)const
    {
        const auto* tr=motions.get(src.motion);
        if(!tr||pass<0||pass>=int(tr->passes.size()))return false;
        const auto& active=tr->passes[size_t(pass)];
        if(src.start>active.end||src.end<active.start||src.end<src.start)return false;
        if(How(src.motion)==Method::Shoulder||How(src.motion)==Method::Fist)
            return collidePad(src,dst,active,How(src.motion)==Method::Fist,out);
        auto test=[&](float t)
        {
            float u=src.portion(t);
            return Snapshot{src.pose(motions,u),dst.target(motions,u),Mix(src.a.size,src.b.size,u)};
        };
        if(!Sweep(curves.profiles,*tr,size_t(pass),src.start,src.end,test,out))return false;
        const float u=src.portion(out.at);
        const V pos=src.at(u).pos;
        return GroundClear(land,pos,dst.at(u).pos)&&BladePath(land,pos,src.pose(motions,u).grip,out.point,tr->shape==Shape::Greatsword);
    }
    bool collidePad(const Travel& src,const Travel& dst,const Pass& active,bool fist,Contact& out)const
    {
        auto sample=[&](float t,Contact& c)
        {
            float u=src.portion(t);
            Frame f=src.pose(motions,u);
            V origin=fist?f.offhand:f.shoulder;
            float radius=(fist?.097f:.194f)*src.at(u).size;
            Body target=dst.target(motions,u);
            if(!Segment(origin,origin,target,radius,10,0,c))return false;
            c.point+=c.normal*radius;c.at=t;
            return true;
        };
        float lo=(std::max)(src.start,active.start),hi=(std::min)(src.end,active.end);
        if(hi<lo)return false;
        int sub=(std::max)(1,int(std::ceil(720*(hi-lo))));
        float before=lo;
        for(int i=0;i<=sub;++i)
        {
            const float t=Mix(lo,hi,float(i)/sub);
            if(!sample(t,out)){before=t;continue;}
            float early=before,late=t;
            for(int j=0;j<9&&late-early>4.e-6f;++j)
            {
                float when=(early+late)*.5f;
                Contact c;
                if(sample(when,c)){late=when;out=c;}else early=when;
            }
            const float witness=src.portion(out.at);
            const float v=src.portion(out.at-.0015f);
            const float u=v==0?src.portion(src.start+.0015f):witness;
            if(u>v+.0001f)
            {
                Frame now=src.pose(motions,u),was=src.pose(motions,v);
                const V motion=fist?now.offhand-was.offhand:now.shoulder-was.shoulder;
                out.velocity=(motion+dst.target(motions,v).center()-dst.target(motions,u).center())/
                    ((src.end-src.start)*(u-v));
            }
            else if(src.end>src.start)out.velocity=(src.b.pos-src.a.pos)/(src.end-src.start);
            const V pos=src.at(witness).pos;
            return GroundClear(land,pos,dst.at(witness).pos)&&GroundClear(land,pos,out.point);
        }
        return false;
    }
};
}
