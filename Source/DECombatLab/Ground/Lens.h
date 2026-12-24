#pragma once
#include "Motion/EdgeTracks.h"
namespace Demi
{
// Projection in metres. Positive screen Y means up. A single model is used by the view, picks and replay.
struct Lens
{
    V focus{},right{0,1,0},up{},front{};
    float pitch=0,range=42,width=30.9f,aspect=16/9.f;
    void measure(float wheel,float viewportAspect,float inward=-1)
    {
        aspect=Clamp(viewportAspect,.6f,3.8f);
        const float farMix=Sat(wheel),close=inward<0?Sat(-wheel):Sat(inward);
        range=Mix(42,46,farMix);
        width=Mix(30.9f,34.6f,farMix)*(1-.18f*close)*(std::max)(1.f,aspect*(9.f/16));
        pitch=Mix(43.5f,49.5f,farMix);
        const float a=pitch*(Pi/180.f);
        front={std::cos(a),0,-std::sin(a)};up=front.cross(right);
    }
    V eye()const{return focus-front*range;}
    float field()const{return 360/Pi*std::atan(width*.5f/range);}
    V project(V at)const
    {
        const V d=at-focus;
        const float z=range+d.dot(front),factor=2*range/(width*(std::max)(.1f,z));
        return {factor*d.dot(right),factor*aspect*d.dot(up),z};
    }
    V ray(V uv)const{return (front+(right*uv.x+up*(uv.y/aspect))*(.5f*width/range)).unit();}
    // Camera translation that would place a world point exactly on a horizontal guide.
    float panX(V world,float screenY)const
    {
        V d=world-focus;
        const float k=screenY*width/(2*range*aspect);
        return (d.dot(up)-k*(range+d.dot(front)))/(std::max)(.16f,up.x-k*front.x);
    }
    float panY(V world,float screenX)const
    {
        V d=world-focus;
        return d.y-screenX*width*(range+d.dot(front))/(2*range);
    }
};

struct Glide
{
    V point{},velocity{};
    void snap(V x){point=x;velocity={};}
    V follow(V goal,float rate,float seconds)
    {
        V origin=point-goal,u=velocity+origin*rate;
        const float e=std::exp(-rate*seconds);
        point=goal+(origin+u*seconds)*e;velocity=(velocity-u*(rate*seconds))*e;
        return point;
    }
};

struct ShotDirection
{
    V subject{},travel{},opponent{};
    float aspect=16/9.f,height=0,weight=0;
    int wheel=0;
    float seconds=0,watch=0;
    float reserve=0,ceiling=.782f;
    bool reset=false,still=false;
};

class Follow
{
    Glide base,height,lead,bias,zoom;
    float clock=10,amount=0;
    V blow{};
    bool valid=false;
public:
    Lens display{};
    void impulse(V from,float energy)
    {
        float decay=amount*std::exp(-clock*29.f);
        if(energy<decay)return;
        clock=0;amount=Sat(energy);blow=from.flat().unit();
    }
    Lens step(const ShotDirection& p)
    {
        const bool snap=p.reset||!valid;
        const float dt=Clamp(p.seconds,0,.13f);
        V goal{0,Sat(float(p.wheel)),Sat(-float(p.wheel))};
        if(snap){zoom.snap(goal);base.snap(p.subject.flat());height.snap(Up*p.subject.z);lead.snap({});bias.snap({});clock=10;}
        valid=true;
        zoom.follow(goal,12.f,dt);
        Lens lens;
        lens.measure(zoom.point.y,p.aspect,zoom.point.z);
        // The terrain beneath the player guides height. A jump never displaces the horizon.
        V ground=base.follow(p.subject.flat(),23.5f,dt)+height.follow(Up*p.subject.z,14.8f,dt);
        float speed=p.travel.flat().len();
        V motion=lead.follow(p.travel.flat().unit()*(.82f*Ease(.76f,5.4f,speed)),8.85f,dt);
        // Move the optical centre on its own track. Crossing the middle detent must not kick the focus.
        lens.focus=ground+motion+Mix(V{.51f,0,.925f},V{-1.4f,0,.89f},zoom.point.y);
        const V rest=lens.focus;
        V difference=(p.opponent-p.subject).flat();
        // Frame a second silhouette inside the HUD only while it is close enough to matter.
        const float worth=Sat(p.weight)*(1-Ease(10.f,17.75f,difference.len()));
        V pan{};
        pan.x=-1.997f*Sat(p.watch)*(1.f-Sat(zoom.point.y));
        if(worth>.0001f)
        {
            const V crown=p.opponent+Up*p.height;
            pan=difference*.135f;
            pan.x=(std::max)(pan.x,lens.panX(crown,p.ceiling));
            pan.x=(std::min)(pan.x,lens.panX(p.opponent,-.635f));
            pan.y=Clamp(pan.y,lens.panY(crown,.774f),lens.panY(crown,-.807f));
            pan.x=Clamp(pan.x,-3.45f,3.78f+3.96f*Sat(p.reserve));
            pan.y=Clamp(pan.y,-3.1f,3.1f);
            pan*=worth;
        }
        if(snap)bias.snap(pan);
        const V eased=bias.follow(pan,10.15f,dt);
        // Bound the bias against the player's own feet and hair separately.
        lens.focus.x+=Clamp(eased.x,lens.panX(p.subject+Up*2,.596f),lens.panX(p.subject,-.493f-.071f*Sat(p.reserve)));
        lens.focus.y+=Clamp(eased.y,lens.panY(p.subject,.521f),lens.panY(p.subject,-.521f));
        if(!lens.focus.valid())lens.focus=rest;
        clock+=dt;
        if(!p.still&&clock<.22f)
        {
            const float q=std::exp(-clock*26.f)*amount;
            lens.focus+=blow*(.129f*q*std::cos(43*clock))+lens.up*(.081f*q*std::sin(64*clock));
        }
        display=lens;
        return lens;
    }
};
}
