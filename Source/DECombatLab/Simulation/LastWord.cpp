#include "Simulation/Fight.h"
namespace Demi
{
void LastWord::prepare(const Survey& land,Root player,Root lord,float height)
{
    *this={};
    enabled=true;attacker=player;victim=lord;lift=height;
    attacker.pos=land.project(attacker.pos);
    const V original=Toward(attacker.pos,victim.pos,-victim.dir);
    approach=victim.pos;
    // A close kill creates room on the lethal recoil. Try the existing
    // line first, then a small lateral approach on a bank or near a wall.
    victim.pos=land.halt(approach,approach+original*Clamp(4.71f-gap(),0.f,1.34f));
    float best=1.e9f;
    for(int i=0;i<23;i++)
    {
        float yaw=((i%2)?1.f:-1.f)*.114f*((i+1)/2);
        const V forward=YawBy(original,yaw);
        V lateral=forward.right()*(forward.y>=0?1.f:-1.f);
        const V base=victim.pos-forward*3.589f;
        const V boot=land.halt(attacker.pos,attacker.pos-forward*Clamp(5.41f-gap(),0.f,2.19f));
        const V goal=land.halt(boot,base+lateral*.15f);
        const float heightCost=std::abs(goal.z-victim.pos.z);
        const float score=(goal-base-lateral*.15f).flat().len()+.328f*std::abs(yaw)+
            1.35f*(std::max)(0.f,heightCost-.43f);
        if(score<best)
        {
            best=score;face=forward;side=lateral;launch=goal;stance=boot;
            if(best<.003f)break;
        }
    }
    ground=land.halt(launch,victim.pos-face*3.54f+side*.594f);
    exit=land.halt(ground,victim.pos-face*3.78f+side*1.18f);
    crown=land.halt(victim.pos,victim.pos-face*.47f-side*3.65f);
    if(Gap(crown,victim.pos)<2.35f)crown=land.halt(victim.pos,victim.pos+face*2.02f+side*2.811f);
}
float LastWord::flight(float t)const
{
    const float u=Ramp(Haul,Land,t);
    const float liftOff=Clamp(1.841f+victim.pos.z-launch.z,1.216f,2.097f);
    return liftOff*4.f*u*(1-u);
}
V LastWord::wound()const
{
    return victim.pos-face*1.642f+Up*2.633f;
}
void Fight::lastWord()
{
    auto& end=finale;
    auto& h=hero();
    auto& k=king();
    const float old=end.action();
    // Only a new press on the configured Executioner key (or its UI
    // button) counts. Held basic attacks and buffered skills are inert.
    if(end.offering())
    {
        for(int i=0;i<keys.count;++i)
        {
            const Press& event=keys.edge[i];
            if(event.key!=Button::SkillKey||event.skill!=Skill::Executioner)continue;
            end.start=(std::max)(LastWord::Brace,end.clock);
            announce(Signal::Execute,h,King,end.start);
            break;
        }
    }
    keys.clear();
    phase=0;
    end.clock+=BeatTime;
    const float t=end.action(),time=end.poseTime();
    // The fatal swing has already spent its cooldown. Complete the
    // landing and commit the real feet to a legal path on the survey.
    float land=Ramp(0,.314f,end.clock);
    h.lift=end.lift*(1-land*land)+end.flight(time);
    h.root.pos=end.place(map,time)+Up*h.lift;
    k.root.pos=map.project(Mix(end.approach,end.victim.pos,Ease(.017f,LastWord::Yield,end.clock)));
    h.root.dir=Facing(h.dir(),Toward(h.at(),k.at(),end.face),BeatTime*10.6f);
    k.root.dir=Facing(k.dir(),YawBy(-end.face,.741f),BeatTime*6.21f);
    h.travelled=(h.at()-h.prior.pos)/BeatTime;
    if(end.chosen())
    {
        if(Crossing(old,t,LastWord::Catch))
            note({Signal::Latch,Hero,King,Action::HeroChainHook,0,-1,end.antler(),end.face});
        if(Crossing(old,t,LastWord::Contact))
            note({Signal::Sever,Hero,King,Action::HeroExecutioner,0,-1,end.wound(),end.face,-end.side});
        if(Crossing(old,t,LastWord::Land+LastWord::Arrest))
            announce(Signal::FinishLand,h,King);
        if(time<LastWord::Return)return;
    }
    else if(end.released()<.97f)return;
    end.done=true;h.lift=0;h.root.pos=map.project(h.root.pos);
    h.wake.clear();h.finalPose={};
    h.wish=h.velocity=h.travelled={};
    pause();
    announce(Signal::Victory,h,King,clock,h.life);
}
}
