#pragma once
#include "Motion/Ledger.h"

namespace Demi
{
// Record true points on the long edge, never an angular approximation or orbit around the actor.
// Keys are spaced on the clip timeline. The renderer may be late without a chord crossing the body.
struct WakeNode
{
    V inner{},outer{},motion{},wing{};
    float age=0,life=0,roll=0,gain=0;
    int serial=0;
    Action move=Action::Still;
    float fade()const
    {
        const float u=Sat(age/life);
        return gain*(1-Ease(.14f,1,u))*(1-.31f*u);
    }
    bool link(const WakeNode& b)const
    {
        return move==b.move&&serial==b.serial&&age>=b.age&&age-b.age<.057f&&(outer-b.outer).sq()<.976f;
    }
    void band(bool cool,V& a,V& b)const
    {
        const float t=age/life;
        float wave=std::sin(roll*1.174f-.85f*t);
        float slide=.154f*wave*(cool?1:-1);
        float mid=(cool?.622f:.746f)+slide;
        float span=(cool?.234f:.217f)*(1-.68f*Ease(.21f,.966f,t));
        const V offset=motion*(.056f*Ease(0,.46f,t))+Up*(.083f*std::sin(roll*.876f+4.7f*t)*(cool?1:-1));
        a=Mix(inner,outer,mid-span)+offset;
        b=Mix(inner,outer,mid+span)+offset;
    }
};
inline Root Between(Root a,Root b,float t)
{
    float start=a.dir.yaw();
    return {Mix(a.pos,b.pos,t),Face(start+AngleDelta(start,b.dir.yaw())*t),Mix(a.size,b.size,t)};
}
class BladeWake
{
    static constexpr int Capacity=192;
    std::array<WakeNode,Capacity> nodes{};
    int start=0,count=0;
    int id=-1;
    int step=0;
    float turn=0,phase=0;
public:
    int size()const{return count;}
    const WakeNode& operator[](int index)const{return nodes[(start+index)%Capacity];}
    void clear(){start=count=step=0;id=-1;turn=phase=0;}
    void advance(float dt)
    {
        for(int i=0;i<count;++i)nodes[(start+i)%Capacity].age+=dt;
        while(count>0&&nodes[start].age>nodes[start].life){start=(start+1)%Capacity;--count;}
    }
    void record(const Library& lib,const Track& tr,Action move,int serial,float prev,float now,Root a,Root b,float dt)
    {
        if(now<=prev||How(move)!=Method::Contact||tr.shape==Shape::Jaw)return;
        bool storm=move==Action::HeroBladestorm;
        bool blade=tr.shape==Shape::Greatsword;
        bool king=tr.shape==Shape::Twin;
        constexpr float Hz=240.f;
        if(serial!=id){id=serial;step=int(std::ceil(prev*Hz-.00001f));}
        if(step<prev*Hz-1.05f)step=int(std::ceil(prev*Hz-.00001f));
        for(;float(step)<=now*Hz+.00012f;++step)
        {
            float time=step/Hz;
            float launch=tr.time.open,complete=tr.time.shut;
            int j=0;
            if(!storm)
            {
                for(;j<int(tr.passes.size());++j)
                {
                    launch=tr.passes[j].start;complete=tr.passes[j].end;
                    if(time<=complete+.074f)break;
                }
            }
            const bool overhead=move==Action::HeroExecutioner;
            const float flareLead=overhead?.104f:.056f;
            if(time<launch-flareLead-.004f||time>complete+(storm?.117f:.074f))continue;
            float blend=Ramp(prev,now,time);
            Root root=Between(a,b,blend);
            auto f=tr.at(time).world(root);
            int marker=serial*32+j;
            bool same=count>0&&(*this)[count-1].serial==marker;
            WakeNode n;
            n.serial=marker;n.move=move;n.age=dt*(1-blend);
            // The tail belongs to the pass, never to the following action.
            // Leave just enough of the first diagonal to cross the second.
            n.life=storm?.51214f:(!blade?.142f:(overhead?.269f:.134f));
            if(move==Action::HeroCrosscut)n.life=j==0?.344f:.193f;
            else if(move==Action::HeroReapingCircle)n.life=.338f;
            else if(move==Action::HartThornWheel)n.life=.301f;
            else if(move==Action::HartLowSweep)n.life=.258f;
            else if(move==Action::HartTwinFang)n.life=.195f;
            else if(king)n.life=.227f;
            n.outer=f.end;
            n.inner=Mix(f.grip,f.end,blade?lib.profiles.sword.front().reach/lib.profiles.sword.back().reach:(king?.603f:.477f));
            n.wing=f.lateral;
            float yaw=(n.outer-n.inner).yaw();
            if(same)
            {
                V path=n.outer-(*this)[count-1].outer;
                n.motion=path.unit();
                float speed=path.len()*Hz;
                n.gain=(.47f*Ease(2.9f,12.f,speed)+.53f*Ease(11.f,32.f,speed))*
                    Ease(launch-flareLead,launch+(storm?.09f:overhead?-.019f:.017f),time)*
                    (1-Ease(complete-.023f,complete+(storm?.117f:.062f),time));
                turn+=AngleDelta(phase,yaw);
            }
            else turn=0;
            phase=yaw;n.roll=turn;
            if(count==Capacity){start=(start+1)%Capacity;--count;}
            nodes[(start+count)%Capacity]=n;++count;
        }
    }
};
}
