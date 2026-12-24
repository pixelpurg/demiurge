#pragma once
#include "Simulation/Fight.h"
namespace Demi
{
// A spectator-grade input producer. It receives the same public pose, warnings and cooldowns
// as the HUD. No references to mutable combat state, clocks, health setters or collision callbacks.
class Rehearsal
{
    int idle=0,lastTick=-1,lastKey=-1,mark=-1,lastWolf=-1;
    float strafe=1,orbitTo=0;
    bool renew=false;
    V jumpMark{};
    FrameInput held{};
public:
    enum class Style{Observer,Drill,Expedition,Read,Flow,Compass,Steering,Press};
    Style style=Style::Expedition;
    void prepare(Style choice){*this=Rehearsal{};style=choice;}
    FrameInput control(const Fight& sim)
    {
        const auto& p=sim.hero();const auto& k=sim.king();
        FrameInput f;
        if(sim.outcome()||style==Style::Observer)return f;
        if(lastTick>=0&&sim.tick-lastTick<6){f.held=held.held;return f;}
        lastTick=sim.tick;
        auto& h=f.held;
        auto key=[&](Skill s)
        {
            f.add(Button::SkillKey,s,h.aim);lastKey=sim.tick;
        };
        auto jump=[&]()
        {
            if(p.hop>=Jump::End&&sim.commands.queuedJump<=0)f.add(Button::JumpKey,Skill::None,h.aim);
        };
        auto ready=[&](Skill slot){return sim.commands.remaining(slot)<.024f;};
        auto legal=[&](V motion){return sim.routeClear(p.at(),p.at()+motion.flat().unit()*1.44f);};
        auto send=[&](){held=f;held.count=0;return f;};
        float now=sim.clock;
        if(style==Style::Steering)
        {
            // Exercise eight approach directions on the same camera-relative
            // floor, a running takeoff, walk speed, then a rooted technique.
            static constexpr int arc[]={2,6,3,7,1,5,4,0};
            const int part=sim.tick/120;
            h.aimed=true;h.aim={p.at()+V{3,0,0},-1,true};
            if(part<8)
            {
                if(part==0&&sim.tick==0)key(Skill::Cut);
                h.cut=true;h.move=Face(arc[part]*Pi*.25f);
                if(sim.tick==300)jump();
                if(part>=6)h.walk=true;
            }
            else if(part==8)
            {
                h.move=V{0,1,0};
                if(sim.tick==984)key(Skill::Crosscut);
            }
            return send();
        }
        if(style==Style::Press)
        {
            int id=sim.commands.following;
            if(!sim.targetable(id)&&sim.tick<720)
            {
                id=sim.closest(20);
                if(id>0)f.add(Button::Left,Skill::None,{sim.bodies[id].at(),id,true});
            }
            if(id>0)
            {
                h.attack=sim.tick<720;
                const auto aim=Toward(p.at(),sim.bodies[id].at());
                h.aim={sim.bodies[id].at(),id,true};
                if(now>.73f&&now<1.59f)h.move=aim.right();
                if(now>=1.59f&&now<2.36f)h.move=aim*-1;
                if(sim.tick==396)key(Skill::Crosscut);
                if(sim.tick==564)jump();
                if(now>4.52f&&now<5.74f)h.move=aim.right()*-1;
            }
            return send();
        }
        if(style==Style::Compass)
        {
            // The same fixed cursor heading with eight run and eight walk vectors.
            // Test the stops, the pivot back through the origin and an airborne cut.
            static constexpr int sectors[8]={0,4,1,5,2,6,3,7};
            const int sector=sim.tick/150;
            const int step=sim.tick%150;
            h.aimed=true;
            h.aim={p.at()+V{4,0,0},-1,true};
            if(sector<16)
            {
                h.walk=sector>=8;
                if(step<120)h.move=Face(sectors[sector%8]*Pi*.25f);
            }
            else if(sector<18)
            {
                h.move={sector==16?1.f:-1.f,0,0};
                if(step==30)jump();
                if(step==42)h.cut=true;
            }
            return send();
        }
        if(style==Style::Drill)
        {
            float t=std::fmod(now,26.f);
            h.move=t<2?V{.35f,.92f,0}:t<4?V{-.35f,-.92f,0}:V{};
            h.aim={p.at()+V{2.3f,1.22f,0},-1,true};
            if(t>1&&t<1.1f)jump();
            if(t>2.2f&&t<2.3f)jump();
            if(t>4.1f&&t<5.6f)h.cut=true;
            if(t>6.3f&&t<6.38f&&ready(Skill::Crosscut))key(Skill::Crosscut);
            if(t>7.91f&&t<8.04f&&ready(Skill::ReapingCircle))key(Skill::ReapingCircle);
            if(t>9.5f&&t<9.6f&&ready(Skill::Executioner))key(Skill::Executioner);
            if(t>11.1f&&t<11.36f)
            {
                h.aim={p.at()+V{-4.1f,5.45f,0},-1,true};
                if(ready(Skill::HeroicLeap)&&!p.busy())key(Skill::HeroicLeap);
            }
            if(t>12.63f&&t<12.7f&&ready(Skill::Bladestorm))key(Skill::Bladestorm);
            if(t>16.62f&&p.storm())key(Skill::Bladestorm);
            if(t>17.7f&&t<18.76f){if(!p.blocking())key(Skill::Brace);h.brace=true;}
            if(t>19&&t<19.05f&&ready(Skill::Charge)){h.aim={Survey::Entry,-1,true};key(Skill::Charge);}
            return send();
        }
        bool read=style==Style::Read;
        bool relaxed=style==Style::Flow;
        int target=sim.closest(45);
        if(target<0)target=sim.closest(45,false);
        for(int j=Guests;j<Actors;++j)
            if(sim.targetable(j)&&(target<Guests||sim.gap(j)<sim.gap(target)))target=j;
        if(target<0)
        {
            if(sim.scene==Stage::Rising)
            {
                h.aim={k.at(),-1,true};h.aimed=true;
                if(sim.gap(1)<3.55f)h.move=Toward(k.at(),p.at());
            }
            return send();
        }
        const auto& foe=sim.bodies[target];h.aim={foe.at(),target,true};h.aimed=true;
        V forward=Toward(p.at(),foe.at());
        float gap=sim.gap(target);
        float comfortable=foe.giant?2.55f:foe.wolf()?1.67f:1.88f;
        bool close=gap<comfortable+(foe.giant?.51f:.37f);
        bool act=p.canThink()||(p.busy()&&!p.storm()&&!p.blocking()&&!p.stun&&sim.book.time(p.act.action).chain-p.act.clock<.12f);
        bool free=act&&!sim.commands.pending&&sim.tick-lastKey>10;
        if(roundingNew(sim,target)){lastWolf=target;strafe=target%2?-1.f:1.f;}
        if(!close)
        {
            h.move=forward;
            if(!sim.routeClear(p.at(),foe.at()))
            {
                h.move={};h.attack=true;
                if(sim.tick%48<6)f.add(Button::Left,Skill::None,h.aim);
            }
        }
        bool escaping=false,hop=false;
        auto dodge=[&](V dir)
        {
            if(dir.flat().sq()<.001f)dir=p.dir().right();
            dir=dir.flat().unit();
            if(!legal(dir))dir=legal(dir.right())?dir.right():-dir.right();
            h.move=dir;escaping=true;
        };
        if(k.live()&&k.giant&&k.busy())
        {
            auto& a=k.act;float t=a.clock;
            V outward=Toward(k.at(),p.at());
            switch(a.action)
            {
            case Action::HartJudgement:
                if(t>.19f&&t<Rule::Caution+Rule::Circuit)
                {
                    // Circle the planted weapon. Take the wider line when the
                    // Warden's body is between the Traveler and the anchor.
                    outward=Toward(a.goal,p.at());
                    float r=Gap(a.goal,p.at());
                    V wanted=YawBy(sim.rites.ray,sim.rites.turn*Pi*.5f);
                    if(wanted.dot(outward)<0)wanted=-wanted;
                    float offset=AngleDelta(outward.yaw(),wanted.yaw());
                    V around=outward.right()*Clamp(sim.rites.turn*1.13f+offset*3.2f,-3,3);
                    float orbit=3.46f+1.58f*Ease(.01f,.83f,-YawBy(outward,sim.rites.turn*.45f).dot(a.heading));
                    V in=outward*Clamp((orbit-r)*2.7f,-3,2);
                    dodge(around+in);
                    if(r<3.2f&&std::abs(offset)<.42f&&t<1.4f)h.move={};
                }
                break;
            case Action::HartHartCharge:
                if(t>.14f&&t<Rule::RunOff&&std::abs((p.at()-a.origin).dot(a.heading.right()))<2.52f)
                    dodge(a.heading.right()*((p.at()-a.origin).dot(a.heading.right())>=0?1.f:-1.f));
                break;
            case Action::HartLowSweep:if(t>.224f&&t<.58f&&sim.gap(1)<4.2f)hop=true;break;
            case Action::HartStomp:if(t>.31f&&t<.61f)hop=true;break;
            case Action::HartNightfall:
                // A perpendicular strafe circles the falling actor and can
                // re-enter the warning. Run out of the actual marked crater
                // once it locks. Do not chase the Warden back in before impact.
                if(t>1.29f&&t<Rule::Drop)
                {
                    const V side=forward.right()*strafe;
                    V away=held.held.move.flat().sq()>.04f?held.held.move:side;
                    if(t<Rule::Stay-.27f)away=side;
                    if(t>Rule::Stay&&Gap(a.goal,p.at())>.21f)away=Toward(a.goal,p.at(),away);
                    if(Gap(a.goal,p.at())<Rule::Crater+.75f)dodge(away);
                    else {h.move={};escaping=true;}
                }
                break;
            case Action::HartStormRift:if(t>.48f&&t<1.68f)escaping=true;break;
            default:break;
            }
        }
        for(const auto& z:sim.hazards)
        {
            if(z.touched||z.shot())continue;
            if(z.kind==Risk::Bottle&&z.age>.132f&&Gap(p.at(),z.target)<z.width+.62f)
            {
                V away=Toward(z.target,p.at(),forward.right()*strafe);
                dodge(away);
                if((z.target-p.at()).flat().sq()<.12f)strafe=away.dot(forward.right())>=0?1.f:-1.f;
            }
            if(z.line())
            {
                V d=p.at()-z.at;
                float reach=d.dot(z.heading);
                float eta=reach/z.speed+(std::max)(0.f,z.arm-z.age);
                if(std::abs(z.heading.right().dot(d))<z.width*.5f+.4f&&eta>0&&eta<.72f)
                {
                    h.move={};escaping=true;
                    if(eta<.461f&&eta>.165f)hop=true;
                }
            }
        }
        if(hop)jump();
        if(p.life<=201&&ready(Skill::LastStand)&&free)
        {
            key(Skill::LastStand);return send();
        }
        if(p.storm()||p.stun>0)return send();
        if(sim.commands.placing)
        {
            h.aim={jumpMark,-1,true};
            if(sim.landing(jumpMark)==Denied::Free)key(Skill::HeroicLeap);
            else f.add(Button::Cancel,Skill::None,h.aim);
            return send();
        }
        if(escaping)return send();
        if(!free)return send();
        if(read&&k.giant&&k.life>100&&sim.rites.clock<70.f&&sim.rites.breath<=sim.rites.clock)
        {
            if(!k.busy()&&sim.gap(1)<3.5f)dodge(-forward+forward.right()*strafe);
            else if(k.busy()&&Ordinary(k.act.action)&&sim.gap(1)<3.7f)dodge(forward.right()*strafe);
            return send();
        }
        if(relaxed&&sim.tick-lastKey<78)return send();
        if(sim.scene==Stage::Pack&&now<1.41f)return send();
        if(ready(Skill::BattleFrenzy)&&gap<4.7f){key(Skill::BattleFrenzy);return send();}
        bool copies=sim.living(Guests,Actors)>0;
        if(!close)
        {
            if(!foe.giant&&ready(Skill::ChainHook)&&gap>3.45f&&gap<=12&&(foe.id==King||sim.scene==Stage::Pack))
            {key(Skill::ChainHook);return send();}
            if(gap>4.75f&&gap<9.97f&&ready(Skill::Charge))
            {key(Skill::Charge);return send();}
            if(gap>4.18f&&gap<12.88f&&ready(Skill::HeroicLeap))
            {
                jumpMark=foe.at()-forward*(foe.space().land+.21f);
                if(sim.landing(jumpMark)==Denied::Free)
                {
                    h.aim={jumpMark,-1,true};key(Skill::HeroicLeap);return send();
                }
            }
            if(gap>3.5f&&gap<7.95f&&ready(Skill::StormHammer))key(Skill::StormHammer);
            return send();
        }
        int cluster=0;
        for(int n=1;n<Actors;++n)if(sim.targetable(n)&&sim.gap(n)<2.86f)++cluster;
        if((cluster>1||copies)&&ready(Skill::ReapingCircle)){key(Skill::ReapingCircle);return send();}
        if(ready(Skill::Bladestorm)&&((sim.scene==Stage::Pack&&sim.pack.open(now))||copies))
        {key(Skill::Bladestorm);return send();}
        if(ready(Skill::Pummel)&&gap<1.93f&&sim.interruptible(foe)&&foe.busy()&&sim.book.time(foe.act.action).open-foe.act.clock>.12f)
        {key(Skill::Pummel);return send();}
        if(ready(Skill::StormHammer)&&foe.stun<=0&&foe.immune<=0&&!copies&&foe.maximum>=400&&(!foe.giant||Ordinary(foe.act.action)))
        {key(Skill::StormHammer);return send();}
        if(ready(Skill::Executioner)&&(!foe.wolf()||foe.life>71)&&!copies){key(Skill::Executioner);return send();}
        if(ready(Skill::Crosscut)){key(Skill::Crosscut);return send();}
        if(ready(Skill::ReapingCircle)&&foe.giant){key(Skill::ReapingCircle);return send();}
        key(Skill::Cut);return send();
    }
private:
    bool roundingNew(const Fight&,int id)const{return id!=lastWolf;}
};
}
