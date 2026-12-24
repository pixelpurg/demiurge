#pragma once
#include "Ground/Lens.h"

namespace Demi
{
// Free the central sightline when a retreat would put the Warden behind
// the health plaque. Two fixed side docks avoid following each head bob.
// The right dock reserves the minimap. No camera or gameplay state is written.
struct ThreatPlate
{
    float phase=0,linger=0,side=-1;
    float scale(float cx)const
    {
        return 1.f-.258f*(1-Ease(760.f,946.f,cx))*Ease(0.f,1.f,phase);
    }
    float center(float cx)const
    {
        const float width=328.f*scale(cx);
        const float dock=side<0?19.f+width:2*cx-323.f-width;
        return Mix(cx,dock,Ease(0.f,1.f,phase));
    }
    void frame(float dt,float cx,float cy,V face,V landing,bool retreat,bool eligible,bool reset)
    {
        if(!eligible){phase=linger=0;return;}
        auto overlaps=[&](V p)
        {
            return std::abs(p.x*cx)<391.f&&(1-p.y)*cy<174.f;
        };
        const bool future=retreat&&overlaps(landing);
        const bool conflict=future||overlaps(face);
        if(reset){phase=0;linger=0;}
        if(conflict)
        {
            if(phase<=.001f)side=(future?landing.x:face.x)*cx<-152.f?1.f:-1.f;
            linger=.48f;
        }
        const float step=Clamp(dt,0,.105f);
        const bool occupied=phase>0&&std::abs(face.x*cx)<422.f&&(1-face.y)*cy<239.f;
        if(!occupied)linger=(std::max)(0.f,linger-step);
        if(reset)phase=conflict?1.f:0.f;
        else phase=Sat(phase+step*(linger>0?3.76f:-2.064f));
    }
};
// Position above the animal's projected length as it turns. Work in the
// same design units as the canvas, including non-widescreen windows. A
// replay reconstructs the same clearances without information from the future.
struct Readout
{
    V mark{};
    float width=0,alpha=1;
    bool visible=false;
};
struct Clarity
{
    const Lens& view;
    float cx,cy;
    V head,boot;
    float unit;
    Readout placed[8]{};
    int count=0;
    V screen(V where)const
    {
        V q=view.project(where);
        return {cx*(1+q.x),cy*(1-q.y),q.z};
    }
    Clarity(const Lens& lens,float halfWidth,float halfHeight,V traveler):
        view(lens),cx(halfWidth),cy(halfHeight)
    {
        boot=screen(traveler);
        head=screen(traveler+Up*2.07f);
        unit=Clamp(2.f*cx/view.width,38.f,99.f);
    }
    Readout above(V center,V heading,bool hound,bool marked,bool stunned)
    {
        Readout r;
        auto p=screen(center+Up*(hound?1.42f:2.39f));
        if(p.x<0||p.x>2*cx||p.z<.01f)return r;
        if(hound)
        {
            // Keep both the extended muzzle and the arched back clean. Sample
            // the volume of the pose instead of following an oscillating ear.
            V jaw=screen(center+heading*.91f+Up*1.32f);
            V rump=screen(center-heading*.77f+Up*1.12f);
            p.y=(std::min)({p.y,jaw.y,rump.y});
        }
        p.y-=11+.069f*unit;
        r.width=hound?(marked?79.f:72.f):78.f;
        if(stunned)p.y-=12;
        const float reach=r.width*.5f+.53f*unit+7;
        const float delta=p.x-head.x;
        const float horizontal=std::abs(delta);
        const float away=1-Ease(reach,reach+45,horizontal);
        // Ease a bar around a shoulder, then above the crown when the two
        // silhouettes coincide. Never let the chip point at a different wolf.
        const float top=head.y-15.f,low=boot.y+13.f;
        const float closeness=Ease(top-74.f,top+12.f,p.y)*(1-Ease(low-11,low+72,p.y));
        const float push=away*closeness;
        const float s=Ease(0,.326f*reach,horizontal);
        p.x+=(delta<0?-1.f:1.f)*push*s*(std::max)(reach+7-horizontal,0.f);
        float room=1-Ease(reach-12,reach+70,std::abs(p.x-head.x));
        float side=Ease(.59f,.858f,Ramp(top,low,p.y));
        float border=Mix((std::min)(p.y,top),(std::min)(p.y+11.f,(std::max)(p.y,low)),side);
        p.y=Mix(p.y,border,room);
        for(int i=0;i<count;++i)
        {
            const auto& a=placed[i];
            const float gap=.5f*(a.width+r.width)+12;
            float proximity=1-Ease(gap,gap+32,std::abs(a.mark.x-p.x));
            float level=stunned?39.f:19.f;
            float tie=1-Ease(level,level+27,std::abs(p.y-a.mark.y));
            if(proximity*tie>0)p.y=Mix(p.y,a.mark.y-level,proximity*tie);
        }
        const float overlap=(1-Ease(reach-16,reach+4,std::abs(p.x-head.x)))*
            Ease(head.y-13,head.y+7,p.y)*(1-Ease(boot.y-8,boot.y+10,p.y));
        r.alpha=1-.78f*overlap;
        r.mark=p;
        r.visible=p.x>=r.width*.5f+5&&p.x<=2*cx-r.width*.5f-5&&p.y>(stunned?41:14)&&p.y<cy*2-116;
        if(r.visible&&count<8)placed[count++]=r;
        return r;
    }
};
}
