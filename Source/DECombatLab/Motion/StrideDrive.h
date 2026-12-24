#pragma once
#include "Motion/Tread.h"

namespace Demi
{
inline constexpr const char* Footwork[3][8]={
    {"Walk_N","Walk_NE","Walk_E","Walk_SE","Walk_S","Walk_SW","Walk_W","Walk_NW"},
    {"Stride_N","Stride_NE","Stride_E","Stride_SE","Stride_S","Stride_SW","Stride_W","Stride_NW"},
    {"Traverse_N","Traverse_NE","Traverse_E","Traverse_SE","Traverse_S","Traverse_SW","Traverse_W","Traverse_NW"}
};
struct StrideDrive
{
    struct Input
    {
        V facing{1,0,0},velocity{};
        float dt=0,scale=1;
        bool hero=true,ground=true,canTravel=true,constrained=false;
    };
    enum class Transition:int {None,Drive,Settle,TurnLeft,TurnRight};
    static constexpr const char* Inflections[]={"","Push_off","Settle","Pivot_left","Pivot_right"};
    struct Result
    {
        const char *first="",*second="",*accent="";
        float time=0,influence=0,mix=0,accentTime=0,accentWeight=0;
        float forwardLean=0,bank=0,angularVelocity=0;
        int paw=-1;
        bool search=false;
    };
    StrideBlend walk;
    bool ready=false,travel=false;
    V look{1,0,0},previous{1,0,0},lastMotion{};
    Transition note=Transition::None;
    float elapsed=10,phase=0,weight=0,bank=0,lean=0,gate=0,recent=0,rotation=0;
    float time=0,offset=0,forward=0,footClock=1;
    Result advance(const Tread& lib,const Input& request)
    {
        Result out;
        const float dt=Clamp(request.dt,0,.12f);
        auto chase=[&](float& v,float x,float k){v=Mix(v,x,1-std::exp(-dt*k));};
        time+=dt;footClock+=dt;
        V face=request.facing.flat().unit();
        if(face.sq()<.5f)face=look;
        const float turn=ready?AngleDelta(look.yaw(),face.yaw()):0;
        float spin=dt>0?turn/dt:0;
        chase(rotation,spin,18);
        look=face;
        V flow=request.canTravel?request.velocity.flat():V{};
        const float speed=flow.len();
        const float natural=speed/(std::max)(.2f,request.scale);
        const bool moves=speed>(travel?.083f:.158f);
        const bool wasTraveling=travel;
        auto emphasize=[&](Transition a){note=a;elapsed=0;};
        gate=(std::max)(0.f,gate-dt);
        if(request.hero&&request.ground&&request.canTravel)
        {
            if(moves&&!wasTraveling)emphasize(Transition::Drive);
            else if(!moves&&wasTraveling&&recent>1.61f)emphasize(Transition::Settle);
            else if(!moves&&gate==0&&std::abs(rotation)>2.87f)
            {
                emphasize(rotation>0?Transition::TurnRight:Transition::TurnLeft);
                gate=.301f;
            }
        }
        else note=Transition::None;
        elapsed+=dt;
        recent=(std::max)(natural,recent-dt*18.f);
        if(moves||!ready)
        {
            const bool run=natural>(walk.family==0?2.17f:1.76f);
            int family=run?(request.constrained&&request.hero?2:1):0;
            float angle=moves?AngleDelta(face.yaw(),flow.yaw()):0;
            StrideBlend target=lib.choose(family,angle,speed,request.scale);
            if(ready&&wasTraveling&&moves&&request.ground)
            {
                const float change=std::abs(AngleDelta(offset,angle));
                if(walk.family!=family||change>.726f||std::abs(turn)>.665f)
                {
                    SolePose end=walk.at(phase).face(previous);
                    SolePose future=walk.at(phase+.047f*walk.hz).face(previous);
                    float candidate=Tread::transition(end,future,target,face,phase);
                    float old=end.diff(target.at(phase).face(face));
                    float after=end.diff(target.at(candidate).face(face));
                    if(after+.0027f<old)
                    {
                        phase=candidate;
                        out.search=true;
                    }
                }
            }
            else if(!wasTraveling&&weight<.07f)phase=family==0?.086f:.044f;
            offset=angle;
            walk=target;
        }
        ready=true;
        float desired=moves?Ease(.012f,.53f,natural):0.f;
        chase(weight,desired,moves?33.f:25.f);
        if(std::abs(weight-desired)<.001f)weight=desired;
        if(!moves)walk.hz=0;
        float next=phase+dt*walk.hz;
        if(request.ground&&moves&&dt>0&&footClock>.105f&&weight>.48f&&!out.search)
        {
            // Feet are offset by half a cycle. Pitch and foley can change without affecting the support test.
            float strike=walk.family==0?.0625f:.011f;
            int k=int(std::floor((phase-strike)*2)),j=int(std::floor((next-strike)*2));
            if(j!=k){out.paw=j&1;footClock=0;}
        }
        phase=Cycle(next);
        out.time=phase;
        out.first=Footwork[walk.family][walk.a];out.second=Footwork[walk.family][walk.b];
        out.mix=walk.t;out.influence=weight;
        if(note!=Transition::None)
        {
            bool pivot=note==Transition::TurnLeft||note==Transition::TurnRight;
            float duration=pivot?.36f:note==Transition::Settle?.33f:.21f;
            float t=Sat(elapsed/duration);
            out.accent=Inflections[int(note)];out.accentTime=t;
            float strength=pivot?.854f:note==Transition::Settle?.58f:.35f;
            out.accentWeight=Ease(0,.176f,t)*(1-Ease(.52f,1,t))*strength;
            if(t>=1)note=Transition::None;
        }
        const V acceleration=(flow-lastMotion)/(std::max)(.0069f,dt*request.scale);
        float steer=Clamp(acceleration.dot(face.right())*.13f,-6.15f,6.15f);
        float drive=Clamp(acceleration.dot(face)*.079f,-5.5f,5.7f);
        chase(bank,request.ground?steer:0,14.7f);
        chase(lean,request.ground?drive:0,16.8f);
        out.angularVelocity=rotation;out.bank=bank;out.forwardLean=lean;
        previous=face;travel=moves;lastMotion=flow;
        return out;
    }
};
}
