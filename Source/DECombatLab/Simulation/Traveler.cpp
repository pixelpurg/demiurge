#include "Simulation/Fight.h"

namespace Demi
{
Denied Fight::landing(V p)const
{
    if(!p.valid()||!map.legal(p,radius()))return Denied::Invalid;
    if(Gap(p,hero().at())>Rule::CastRadius+.0001f)return Denied::Reach;
    if(!routeClear(hero().at(),p))return Denied::Blocked;
    for(int i=1;i<Actors;++i)
        if(bodies[i].live()&&Gap(p,bodies[i].at())<bodies[i].space().land)return Denied::Occupied;
    return Denied::Free;
}
void Fight::ask(Skill slot,Pointing aim,bool automatic)
{
    if(slot==Skill::None||slot>=Skill::Count)return;
    auto& h=hero();
    if(automatic&&commands.pending)return;
    Request r;r.skill=slot;r.aim=aim;r.repeat=automatic;
    Action a=commands.attack(slot);
    if(!automatic)
    {
        Notice n{Signal::Input,Hero,aim.hover,a,int(slot)};
        n.at=aim.point;n.detail=aim.clear?1:0;note(n);
    }
    if(Projectile(a)||a==Action::HeroCharge)
    {
        float reach=a==Action::HeroCharge?Rule::Drive:slot==Skill::ChainHook?Rule::Hook:Rule::Hammer;
        r.target=targetable(aim.hover)?aim.hover:closest(reach);
    }
    else if(Cleave(a)||a==Action::HeroPummel)
    {
        if(targetable(aim.hover))r.target=aim.hover;
        else if(targetable(commands.following))r.target=commands.following;
        else if(!keys.held.aimed&&targetable(commands.focus))r.target=commands.focus;
        else if(!keys.held.aimed)r.target=closest(a==Action::HeroPummel?2.1f:4.55f);
    }
    if(r.target>=0)r.stamp=bodies[r.target].stamp;
    r.heading=r.target>=0?Toward(h.at(),bodies[r.target].at(),h.dir()):aim.clear?Toward(h.at(),aim.point,h.dir()):h.dir();
    Denied denialCode=commands.store(r);
    if(denialCode!=Denied::Free&&!automatic)
    {
        commands.message(denialCode,slot);
        note({Signal::Refused,Hero,r.target,a,int(denialCode)});
    }
    else if(!automatic&&(h.busy()||h.hold>0||commands.remaining(slot)>0))
        note({Signal::Buffered,Hero,r.target,a,int(slot)});
}
void Fight::press(const Press& k)
{
    auto& h=hero();
    auto aim=k.aim;
    if(k.key==Button::JumpKey)
    {
        commands.queuedJump=.154f;
        note({Signal::Input,Hero,-1,Action::Still,-2});return;
    }
    if(k.key==Button::Cancel)
    {
        if(commands.placing)commands.placing=false;
        else{commands.release();commands.dragging=false;commands.pending={};commands.focus=-1;cursorOrder=false;h.brain.cancel();}
        return;
    }
    if(k.key==Button::Cycle)
    {
        int startAt=(std::max)(0,commands.focus);
        if(!targetable(startAt)){commands.focus=closest(60,false);return;}
        for(int j=1;j<=Actors;++j)
        {
            int t=(j+startAt)%Actors;
            if(targetable(t)){commands.focus=t;break;}
        }
        return;
    }
    bool leap=k.key==Button::SkillKey&&k.skill==Skill::HeroicLeap;
    if(commands.placing&&(leap||k.key==Button::Left))
    {
        Denied ready=aim.clear?landing(aim.point):Denied::Invalid;
        if(ready!=Denied::Free){commands.message(ready,Skill::HeroicLeap);return;}
        commands.placing=false;ask(Skill::HeroicLeap,aim,false);return;
    }
    if(k.key==Button::Left)
    {
        commands.release();commands.dragging=false;
        if(sighted(aim.hover))
        {
            commands.pending={};commands.focus=commands.following=aim.hover;
            commands.followStamp=bodies[aim.hover].stamp;cursorOrder=false;h.brain.cancel();
        }
        else if(aim.clear)
        {
            commands.focus=-1;commands.dragging=true;commands.dragIn=.115f;
            if(commands.pending.skill==Skill::Cut)commands.pending={};
            marker=map.closest(aim.point,radius());groundMark=.68f;cursorOrder=true;
            Circle avoid{};
            int nearBody=closest(40);
            if(nearBody>=0)
            {
                const auto& foe=bodies[nearBody];
                float edge=(std::min)(foe.space().stance+.27f,gap(nearBody)-.023f);
                if(Gap(marker,foe.at())>edge+.1f)avoid={foe.at(),edge};
            }
            makeRoute(h,marker,avoid);
        }
        return;
    }
    if(k.key!=Button::SkillKey||k.skill==Skill::None)return;
    if(k.skill==Skill::Bladestorm&&h.storm())
    {
        // Ignore early presses instead of queuing a cancellation at the boundary.
        if(h.act.clock+.00001f<Rule::StormCommit)return;
        stop(h,true);commands.pending={};return;
    }
    if(k.skill!=Skill::Cut)commands.dragging=false;
    if(k.skill==Skill::Bladestorm&&commands.pending.skill==Skill::Bladestorm)
    {
        commands.pending={};return;
    }
    if(leap)
    {
        if(commands.remaining(k.skill)>Rule::Delay)commands.message(Denied::Cooling,k.skill);
        else{commands.placing=true;commands.pending={};commands.release();}
        return;
    }
    commands.placing=false;
    const bool borrow=k.skill==Skill::Crosscut||k.skill==Skill::Executioner||k.skill==Skill::ReapingCircle||k.skill==Skill::BattleFrenzy;
    if(k.skill!=Skill::Cut&&!(borrow&&keys.held.attack&&!keys.held.aimed))commands.release();
    else if(borrow&&commands.following>=0)commands.linked=true;
    if(k.keycap&&!targetable(aim.hover))aim.clear=false;
    ask(k.skill,aim,false);
}
Denied Fight::commit(Request& r)
{
    auto& h=hero();
    Skill slot=r.skill;Action a=commands.attack(slot);
    if(h.hold>0||commands.remaining(slot)>.000005f)return Denied::Recovering;
    if(h.stun>0)return h.stun<Rule::Delay?Denied::Recovering:Denied::Stunned;
    if(h.jumping()&&(slot==Skill::Charge||slot==Skill::HeroicLeap))return Denied::Recovering;
    if(h.busy()&&!h.blocking())
    {
        const auto& t=book.time(h.act.action);
        const bool priority=slot!=Skill::Cut&&!h.jumping()&&h.act.replaceable(t);
        float gate=h.act.link(t);
        if(!priority&&(gate<=0||h.act.clock+.00001f<gate))return Denied::Recovering;
    }
    if(slot==Skill::Brace&&!keys.held.brace)return Denied::Released;
    if(slot==Skill::LastStand&&h.life>=h.maximum)return Denied::Full;
    V origin=h.at(),aim=r.heading,to=r.aim.point;
    int id=r.target;
    if(id>=0&&(!targetable(id)||bodies[id].stamp!=r.stamp))return Denied::Lost;
    if(id>=0&&!sighted(id))return Denied::Blocked;
    if(id>=0)
    {
        to=bodies[id].at();
        aim=Toward(origin,to,h.dir());
    }
    if(slot==Skill::HeroicLeap)
    {
        auto status=landing(to);if(status!=Denied::Free)return status;
        aim=Toward(origin,to,h.dir());
    }
    if(slot==Skill::Charge||Projectile(a))
    {
        float d=Gap(origin,to);
        float reach=slot==Skill::Charge?Rule::Drive:slot==Skill::ChainHook?Rule::Hook:Rule::Hammer;
        if(id>=0&&d>reach+.0001f)return Denied::Reach;
        if(id>=0&&!routeClear(origin,to))return Denied::Blocked;
        if(slot==Skill::Charge)
        {
            if(id<0)
            {
                d=r.aim.clear?Clamp(d,1,reach):reach;
                to=map.halt(origin,origin+aim*d,radius());
                if(Gap(origin,to)<.999f)return Denied::Blocked;
            }
            else if(d<1)return Denied::Reach;
        }
        else if(id<0)to=origin+aim*reach;
    }
    if(slot==Skill::LastStand||slot==Skill::BattleFrenzy||slot==Skill::Bladestorm)aim=h.dir();
    if(h.busy())stop(h,h.act.replaceable(book.time(h.act.action)));
    if(slot!=Skill::Brace)commands.spend(slot,book.cooldown(slot));
    if(slot==Skill::Charge||slot==Skill::HeroicLeap||slot==Skill::Bladestorm)
    {
        cursorOrder=false;h.brain.cancel();commands.release();
        if(slot!=Skill::Bladestorm)h.hop=Jump::End;
    }
    if(id>=0&&(slot==Skill::Charge||slot==Skill::Cut||Projectile(a)))commands.focus=id;
    if(slot!=Skill::Brace&&slot!=Skill::LastStand&&slot!=Skill::BattleFrenzy)
        commands.switchSide(a,book.time(a).length);
    start(h,a,id,aim,to);
    commands.explainTime=0;
    if(slot==Skill::LastStand)
    {
        int add=(std::min)(h.maximum-h.life,Rule::Heal);
        h.life+=add;h.healAge=0;
        announce(Signal::Cure,h,Hero,float(add),add);
    }
    if(slot==Skill::BattleFrenzy)fever=Rule::BonusLeft;
    return Denied::Free;
}
void Fight::jump()
{
    auto& h=hero();
    if(commands.queuedJump<=0||h.stun>0||h.hold>0||h.hop<Jump::Land+.088f||
        h.busy(Action::HeroCharge)||h.busy(Action::HeroHeroicLeap))return;
    h.hop=0;commands.queuedJump=0;
}
void Fight::input()
{
    auto& h=hero();const auto& held=keys.held;
    if(!h.live()){keys.clear();return;}
    const bool moving=held.move.flat().sq()>.0025f;
    const bool fresh=moving&&(commands.previousMove.sq()<.0025f||commands.previousMove.dot(held.move)<.40f);
    commands.previousMove=held.move;
    if(commands.following>=0)
    {
        int id=commands.following;
        const bool lost=!sighted(id)||bodies[id].stamp!=commands.followStamp;
        if(lost||(!held.attack&&commands.linked)||held.aimed)
        {
            if(lost&&commands.focus==id)commands.focus=-1;
            commands.release();
        }
    }
    if(commands.focus>=0&&!sighted(commands.focus))commands.focus=-1;
    if(commands.pending.target>=0)
    {
        const auto& wait=commands.pending;
        if(!sighted(wait.target)||bodies[wait.target].stamp!=wait.stamp)
        {
            if(!wait.repeat)commands.message(Denied::Lost,wait.skill);
            commands.pending={};
        }
    }
    if(h.blocking()&&!held.brace){stop(h);commands.explainTime=0;}
    bool deliberate=false;
    for(int k=0;k<keys.count;++k)
    {
        const Press& edge=keys.edge[k];
        deliberate|=edge.key==Button::SkillKey||edge.key==Button::Left;
        press(edge);
    }
    keys.count=0;
    if(!held.ground||moving||held.aimed)commands.dragging=false;
    if(moving)
    {
        cursorOrder=false;h.brain.cancel();
        if(!held.attack&&(!deliberate||commands.following<0||gap(commands.following)>entryRange(commands.following)))commands.release();
        if(fresh&&!deliberate&&!held.attack&&!held.cut&&commands.pending.skill==Skill::Cut)commands.pending={};
    }
    else if(commands.dragging&&commands.dragIn<=0&&held.aim.clear&&Gap(held.aim.point,marker)>.34f)
    {
        // The original terrain click owns the drag, including when it crosses a body.
        Pointing next=held.aim;next.hover=-1;
        press({Button::Left,Skill::None,next});
    }
    const int id=commands.following;
    const bool nearEnemy=id>=0&&gap(id)<=entryRange(id)+(commands.linked?Rule::HoldMargin:0);
    const bool repeat=(held.cut||nearEnemy)&&!commands.placing;
    if(!repeat&&commands.pending.repeat)commands.pending={};
    if(repeat&&!commands.pending&&h.hold<=0&&h.stun<=0&&!h.storm()&&!h.blocking())
    {
        // Recheck reach on the first eligible tick. Holding doesn't enqueue
        // an attack that can fire after button-up.
        bool ready=!h.busy();
        if(h.busy())
        {
            float gate=h.act.link(book.time(h.act.action));
            ready=gate>0&&h.act.clock+.00001f>=gate;
        }
        if(ready)
        {
            auto aim=held.aim;
            if(nearEnemy)aim={bodies[id].at(),id,true};
            ask(Skill::Cut,aim,true);
            if(nearEnemy)commands.pending.pursuit=true;
        }
    }
    if(commands.pending)
    {
        Request r=commands.pending;
        const bool initial=r.pursuit&&!commands.linked;
        auto reply=commit(r);
        if(reply!=Denied::Recovering)
        {
            if(reply!=Denied::Free&&!r.repeat)
            {
                commands.message(reply,r.skill);
                note({Signal::Refused,Hero,r.target,Card(r.skill).action,int(reply)});
            }
            if(reply==Denied::Free&&r.skill==Skill::Cut)
            {
                h.act.automatic=r.repeat&&!initial;
                if(id>=0&&r.target==id)commands.linked=true;
                if(!held.attack)commands.release();
            }
            commands.pending={};
        }
    }
    if(h.busy()&&!Basic(h.act.action)&&!h.blocking()&&!h.storm()&&(moving||cursorOrder)&&!commands.pending&&!repeat)
    {
        const auto& t=book.time(h.act.action);
        if(t.move>0&&h.act.clock>=t.move+(h.act.hit?0:t.missLag))stop(h);
    }
    jump();
    playerMove();
}
void Fight::playerMove()
{
    auto& h=hero();auto& b=h.brain;
    const auto& held=keys.held;
    if(h.stun>0||h.pull>0||h.hold>0)return;
    float speed=(held.walk?Rule::Walk:Rule::HeroSpeed)*(h.blocking()?.5f:h.storm()?.804f:1);
    const bool cutting=h.busy()&&Basic(h.act.action);
    if(h.busy()&&!h.blocking()&&!h.storm())
    {
        auto& c=h.act;
        const bool air=h.jumping()&&(Cleave(c.action)||c.action==Action::HeroPummel);
        if(cutting&&(air||cursorOrder||held.move.sq()>.0025f))c.steering=true;
        if(!c.steering&&!air)return;
        const auto& t=book.time(c.action);
        const bool active=c.clock+BeatTime>=t.open&&c.clock<t.shut;
        speed=held.walk?Rule::Walk:air?Rule::HeroSpeed:active?Rule::ThroughCut:Rule::Steering;
        // Keep planted techniques and automatic pursuit out of the free movement path.
        // A ground click uses the same obstacle-aware route as running between attacks.
        if(!cutting||!cursorOrder)
        {
            h.wish=held.move.flat().unit()*speed;
            return;
        }
    }
    if(held.move.sq()>.0025f)h.wish=held.move.flat().unit()*speed;
    else if(commands.following>=0)
    {
        auto& enemy=bodies[commands.following];
        walkTo(h,enemy.at(),speed,(std::max)(enemy.space().stance+.08f,entryRange(enemy.id)-.24f));
    }
    else if(cursorOrder)
    {
        while(b.post<int(b.road.size())&&Gap(b.road[b.post],h.at())<.119f)++b.post;
        if(b.post>=int(b.road.size())){cursorOrder=false;h.brain.cancel();}
        else
        {
            V next=b.road[b.post];
            if(!routeClear(h.at(),next)&&b.repath<=0){makeRoute(h,marker);return;}
            V desired=Toward(h.at(),next);
            float scale=b.post==int(b.road.size())-1?Sat(Gap(h.at(),next)*2.69f):1.f;
            for(int i=1;i<Actors;++i)if(targetable(i))
            {
                const auto& f=bodies[i];V inward=Toward(h.at(),f.at());
                if(gap(i)>f.space().stance+1.17f||desired.dot(inward)<.32f)continue;
                if(Gap(marker,f.at())<f.space().stance+.03f&&gap(i)<f.space().stance+.14f)
                {cursorOrder=false;scale=0;break;}
                float sign=inward.right().dot(desired)>=0?1.f:-1.f;
                desired=Mix(desired,inward.right()*sign,.89f*(1-Ease(f.space().stance,f.space().stance+.86f,gap(i)))).unit();
            }
            h.wish=desired*(speed*scale);
        }
    }
    if(h.storm()||cutting)return;
    V gaze=h.wish;
    if((held.aimed||h.blocking())&&held.aim.clear)gaze=held.aim.point-h.at();
    else if(commands.following>=0)gaze=bodies[commands.following].at()-h.at();
    else if(commands.focus>=0&&gap(commands.focus)<6.2f)gaze=bodies[commands.focus].at()-h.at();
    else if(held.aim.hover>0&&targetable(held.aim.hover))gaze=bodies[held.aim.hover].at()-h.at();
    else if(gaze.sq()<.001f&&held.aim.clear)gaze=held.aim.point-h.at();
    h.root.dir=Facing(h.dir(),gaze,(h.blocking()?13.f:15.7f)*BeatTime);
}
void Fight::stepPlayer(Fighter& f)
{
    auto& c=f.act;
    if(!f.busy()||f.blocking())return;
    const Timing& t=book.time(c.action);
    if(f.storm())return;
    bool rushing=f.busy(Action::HeroCharge);
    const bool trackCut=Basic(c.action)&&c.clock<t.open;
    if((!c.locked||trackCut)&&targetable(c.aim)&&bodies[c.aim].stamp==c.stamp&&
       (Projectile(c.action)||rushing||Cleave(c.action)))
    {
        V goal=bodies[c.aim].at();
        if(!rushing||routeClear(c.origin,goal))
        {
            c.heading=Toward(trackCut?f.at():c.origin,goal,c.heading);
            if(rushing)c.goal=c.origin+c.heading*Clamp(Gap(c.origin,goal),.68f,c.reach);
        }
    }
    // Keep the feet independent while strafing. Explicit aim can redirect the sword
    // throughout either slash, within a bounded turn per physical contact sample.
    const bool cut=Basic(c.action);
    if(cut)
    {
        if(keys.held.aimed&&keys.held.aim.clear)
            c.heading=Toward(f.at(),keys.held.aim.point,c.heading);
        else if(c.steering&&f.wish.sq()>.0025f&&!targetable(c.aim)&&!keys.held.aim.clear)
            c.heading=f.wish.flat().unit();
    }
    f.root.dir=Facing(f.dir(),c.heading,BeatTime*(rushing?18.3f:cut&&c.clock>=t.open?12.f:29.f));
    if(f.busy(Action::HeroHeroicLeap))
    {
        float u=Ramp(t.stepIn,t.stepOut,c.clock);
        if(c.cross(t.stepIn)&&landing(c.goal)!=Denied::Free)
        {
            commands.spend(Skill::HeroicLeap,0);commands.message(Denied::Occupied,Skill::HeroicLeap);
            announce(Signal::SkillReturn,f,-1,0,int(Skill::HeroicLeap));stop(f,true);return;
        }
        f.root.pos=Mix(c.origin,c.goal,u);f.lift=Rule::Arch(u,.96f);
        if(c.cross(t.stepIn))announce(Signal::JumpOff,f);
        if(c.cross(t.stepOut))announce(Signal::JumpLand,f);
        return;
    }
    if(rushing)
    {
        if(!c.locked&&(c.clock>=t.commit||Gap(f.at(),c.goal)<=1.4f||c.aim<0))
        {c.locked=true;announce(Signal::Lock,f,c.aim);}
        if(c.aim>=0&&!targetable(c.aim))c.halted=true;
        if(c.clock<t.stepOut&&!c.hit&&!c.halted)
        {
            float u=Ramp(t.stepIn,t.stepOut,c.clock);
            float drive=(u<.14f?u*u/.28f:u-.07f)/.93f;
            float d=Gap(c.origin,c.goal)-(c.aim>=0?.54f:0);
            V dest=c.origin+c.heading*(drive*(std::max)(.01f,d));
            f.root.pos=map.halt(f.at(),dest,radius());
            if(Gap(dest,f.at())>.01f)c.halted=true;
        }
        return;
    }
    // Once movement takes ownership it keeps it through recovery. Releasing a key
    // cannot spend the rest of the authored lunge, including after a landing.
    if(t.travel>0&&!c.steering&&!f.jumping())
    {
        float delta=Ease(t.stepIn,t.stepOut,c.clock)-Ease(t.stepIn,t.stepOut,c.old);
        f.root.pos=map.slide(f.at(),c.heading*(t.travel*delta),radius());
    }
    if(Projectile(c.action)&&c.cross(t.open))missile(f);
}
}
