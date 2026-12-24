#pragma once
#include "Motion/Force.h"
namespace Demi
{
// Continuous intent is sampled each step. Capture the exact point and hovered body on a press.
// A paused session drops unconsumed edges, including clicks which opened the pause surface.
struct Pointing
{
    V point{};
    int hover=-1;
    bool clear=false;
};
struct Controls
{
    V move{};
    Pointing aim{};
    bool walk=false,cut=false,brace=false,attack=false,aimed=false,ground=false;
};
enum class Button:uint8_t{SkillKey,JumpKey,Left,Cancel,Cycle};
struct Press
{
    Button key=Button::SkillKey;
    Skill skill=Skill::None;
    Pointing aim{};
    bool keycap=false;
};
struct FrameInput
{
    static constexpr int Capacity=36;
    Controls held{};
    Press edge[Capacity]{};
    int count=0;
    bool add(Button key,Skill action,Pointing aim,bool panel=false)
    {
        if(count>=Capacity)return false;
        edge[count++]={key,action,aim,panel};
        return true;
    }
    void clear(){count=0;held={};}
};
enum class Denied:uint8_t
{
    Free,Recovering,Cooling,Air,Stunned,Reach,Blocked,Occupied,Invalid,Stale,Interrupted,Full,Anchored,Released,Lost
};
inline const char* Explain(Denied k)
{
    switch(k)
    {
    case Denied::Recovering:return "Still recovering";
    case Denied::Cooling:return "On cooldown";
    case Denied::Air:return "Wait for the landing";
    case Denied::Stunned:return "Stunned";
    case Denied::Reach:return "Out of range";
    case Denied::Blocked:return "Path blocked";
    case Denied::Occupied:return "Landing occupied";
    case Denied::Invalid:return "Choose a clear spot";
    case Denied::Stale:return "Too early";
    case Denied::Interrupted:return "Interrupted";
    case Denied::Full:return "Already at full health";
    case Denied::Anchored:return "The Warden resists the pull";
    case Denied::Released:return "Already released";
    case Denied::Lost:return "Target lost";
    default:return "";
    }
}
struct Request
{
    Skill skill=Skill::None;
    Pointing aim{};
    V heading{};
    int target=-1,stamp=-1;
    double issued=0;
    bool repeat=false,pursuit=false;
    explicit operator bool()const{return skill!=Skill::None;}
};

struct Buffer
{
    static constexpr int Count=int(Skill::Count);
    Request pending{};
    double now=0;
    double until[Count]{};
    double last[Count]{};
    int focus=-1,following=-1,followStamp=-1;
    // Only the original press owns a pursuit. Cursor motion never changes its target.
    V previousMove{};
    float dragIn=0,explainTime=0,queuedJump=0;
    bool linked=false,dragging=false;
    void release()
    {
        if(pending.pursuit)pending={};
        following=followStamp=-1;linked=false;
    }
    bool placing=false,nextReturn=false;
    double returnBy=0;
    Denied note=Denied::Free;
    Skill reason=Skill::None;
    void pause()
    {
        pending={};release();placing=false;queuedJump=0;previousMove={};dragging=false;
    }
    float remaining(Skill k)const{return float((std::max)(0.,until[int(k)]-now));}
    float fraction(Skill k)const
    {
        double d=until[int(k)]-last[int(k)];
        return d>0?Sat(float((until[int(k)]-now)/d)):0;
    }
    void message(Denied why,Skill forKey=Skill::None,float delay=.68f)
    {
        reason=forKey;note=why;explainTime=delay;
    }
    void spend(Skill k,float cd)
    {
        last[int(k)]=now;
        until[int(k)]=now+cd;
    }
    Denied store(Request r)
    {
        if(!r)return Denied::Invalid;
        if(pending&&r.repeat)return Denied::Recovering;
        if(!r.repeat)pending={};
        if(remaining(r.skill)>Rule::Delay+.000001f)return Denied::Cooling;
        r.issued=now;
        pending=r;
        return Denied::Free;
    }
    void tick(float dt)
    {
        now+=dt;
        if(queuedJump>0)queuedJump-=dt;
        if(explainTime>0)explainTime-=dt;
        if(dragIn>0)dragIn-=dt;
        if(now>returnBy)nextReturn=false;
        if(pending&&now-pending.issued>Rule::Delay+1.e-7)
        {
            if(!pending.repeat)message(Denied::Stale,pending.skill);
            pending={};
        }
    }
    Action attack(Skill k)const{return k==Skill::Cut&&nextReturn?Action::HeroReturn:Card(k).action;}
    void switchSide(Action a,float length)
    {
        nextReturn=a==Action::HeroCut;
        returnBy=now+length+.42;
    }
};
struct Pulse
{
    static constexpr int Hz=120;
    static constexpr float Step=1.f/Hz;
    double balance=0,skipped=0;
    int ticks=0;
    void clear(){balance=0;}
    // A suspended application must not simulate minutes of incoming attacks on resume.
    template<class T> int walk(double seconds,T&& next)
    {
        if(!std::isfinite(seconds)||seconds<=0)return 0;
        if(seconds>.25){skipped+=seconds-.25;seconds=.25;}
        balance+=seconds*Hz;
        int steps=0;
        while(balance+1.e-7>=1)
        {
            balance-=1;next(Step);++ticks;++steps;
        }
        return steps;
    }
};
}
