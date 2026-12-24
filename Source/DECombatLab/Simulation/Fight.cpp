#include "Simulation/Fight.h"

namespace Demi
{
float Fight::random(float a,float b)
{
    randomState+=0x9e3779b9u;
    return Mix(a,b,Rule::Die(randomState));
}
int Fight::living(int first,int last)const
{
    int n=0;
    for(int i=first;i<last;++i)if(bodies[i].live())++n;
    return n;
}
int Fight::closest(float limit,bool visible)const
{
    int pick=-1;
    for(int i=1;i<Actors;++i)
    {
        if(!targetable(i))continue;
        float d=gap(i);
        if(d>limit||(visible&&!routeClear(hero().at(),bodies[i].at())))continue;
        limit=d;pick=i;
    }
    return pick;
}
int Fight::underRay(V eye,V ray)const
{
    float best=1.e5f;
    int hover=-1;
    for(int id=1;id<Actors;++id)if(targetable(id))
    {
        const auto& f=bodies[id];
        auto part=[&](Body body,float pad)
        {
            V point,axis;float t=0;
            float d2=Nearest(eye,eye+ray*130,body,point,axis,t);
            float radiusHere=body.radius+pad;
            if(d2>radiusHere*radiusHere)return;
            float depth=t*130-std::sqrt((std::max)(0.f,radiusHere*radiusHere-d2));
            if(depth<best){best=depth;hover=id;}
        };
        V lift=Up*f.root.size;
        part(f.motion().target(book,1),.143f);
        if(f.wolf())part({f.at()+Up*.72f-f.dir()*.59f,f.at()+Up*1.04f+f.dir()*.83f,.38f},.072f);
        else part({f.at()+lift*.28f,f.at()+lift*1.73f,.378f*f.root.size},.075f);
    }
    return hover;
}
V Fight::predicted(const Fighter& f,float duration)const
{
    V vel=f.travelled.flat();
    if(vel.sq()>36)vel=vel.unit()*6;
    return map.halt(f.at(),f.at()+vel*duration,radius());
}
void Fight::note(Notice n)
{
    n.tick=tick;
    if(!n.take&&n.from>=0&&n.from<Actors)n.take=bodies[n.from].act.id;
    events.push_back(n);
}
void Fight::announce(Signal what,const Fighter& f,int target,float value,int number,int pass)
{
    Notice n{what,f.id,target,f.act.action,number,pass,f.at(),f.dir(),f.travelled};
    n.amount=value;n.clock=f.act.clock;n.scale=f.root.size;
    note(n);
}
void Fight::stage(Stage s)
{
    scene=s;phase=0;
    announce(Signal::Stage,hero(),-1,clock,int(s));
}
void Fight::deploy(int id,Kind kind,V p,V face,float size,int hp)
{
    auto& f=bodies[id];
    f=Fighter{};f.id=id;f.stamp=++incarnation;f.exists=true;f.kind=kind;
    f.root=f.prior={map.closest(p,radius()),face.flat().unit(),size};
    f.life=f.maximum=hp;
}
void Fight::begin(unsigned choice,bool challenge)
{
    if(!valid)return;
    events.clear();hazards.clear();impacts.clear();
    keys={};commands={};pack={};rites={};finale={};
    marker=markDir={};cursorOrder=false;seed=randomState=choice;
    for(auto& f:bodies)f=Fighter{};
    serial=incarnation=wave=tick=0;
    clock=phase=stepClock=fever=groundMark=denial=0;
    scene=challenge?Stage::Pack:Stage::Study;
    deploy(Hero,Kind::Traveler,Survey::Entry,Toward(Survey::Entry,Survey::Home),1,Rule::Life);
    stage(scene);
    if(challenge)enterPack();
}
void Fight::pause()
{
    keys.clear();commands.pause();cursorOrder=false;hero().brain.cancel();
    if(hero().blocking())stop(hero());
}
void Fight::feed(const FrameInput& inputFrame)
{
    keys.held=inputFrame.held;
    for(int i=0;i<inputFrame.count&&keys.count<FrameInput::Capacity;++i)
        keys.edge[keys.count++]=inputFrame.edge[i];
}
void Fight::makeRoute(Fighter& f,V to,Circle avoid)
{
    auto& b=f.brain;
    b.cancel();
    b.destination=map.closest(to,radius());
    b.repath=f.traveler()?.31f:.258f+.022f*f.id;
    if(!navigator.route(map,f.at(),b.destination,b.road,avoid,radius())&&avoid.radius)
        navigator.route(map,f.at(),b.destination,b.road,{},radius());
}
void Fight::walkTo(Fighter& f,V goal,float speed,float exclusion)
{
    auto& b=f.brain;
    float d=Gap(f.at(),goal);
    if(d<=exclusion+.015f){f.wish={};return;}
    if(!routeClear(f.at(),goal))
    {
        if(b.repath<=0||Gap(b.destination,goal)>1.23f)makeRoute(f,goal);
        while(b.post<int(b.road.size())&&Gap(f.at(),b.road[b.post])<.175f)++b.post;
        if(b.post>=int(b.road.size())){f.wish={};return;}
        goal=b.road[b.post];
    }
    f.wish=Toward(f.at(),goal)*((std::min)(speed,(d-exclusion)*6.f));
}
void Fight::start(Fighter& f,Action a,int target,V aim,V destination)
{
    if(How(a)==Method::None)return;
    if(f.busy())stop(f,true);
    auto& c=f.act;
    c={};c.action=a;c.id=++serial;c.aim=target;c.stamp=target>=0?bodies[target].stamp:-1;
    c.origin=f.at();c.heading=aim.flat().sq()>.01f?aim.flat().unit():f.dir();c.goal=destination;c.reach=Gap(c.origin,c.goal);
    f.wish={};
    // One horizontal motor. A moving cut carries the stride it entered on,
    // a planted technique cancels drift before the first weapon sample.
    if(Basic(a)&&(keys.held.move.sq()>.0025f||cursorOrder||f.jumping()))c.steering=true;
    if(!f.traveler()||(!f.blocking()&&!c.steering))f.velocity={};
    if(a==Action::HeroBladestorm)c.heading=f.dir();
    if(a==Action::HeroCharge)
    {
        const Timing& t=book.time(a);
        c.rate=(t.stepOut-t.stepIn)/(std::max)(.246f,(c.reach-(target<0?0:.62f))/16.8f+.044f);
    }
    if(a==Action::GuardReap||a==Action::HartLowSweep)
        c.grade=Clamp(map.level(hero().at())-map.level(f.at()),-.29f,.29f);
    announce(Signal::Start,f,target,book.time(a).length);
}
void Fight::stop(Fighter& f,bool cancel)
{
    if(!f.busy())return;
    if(cancel)announce(Signal::Abort,f,f.act.aim);
    if(f.blocking())commands.spend(Skill::Brace,book.cooldown(Skill::Brace));
    if(f.primary()&&cancel)
    {
        if(f.busy(Action::HartBeamLeap)||f.busy(Action::HartJudgement))rites.awaiting=false;
        if(f.giant)rites.next=(std::max)(rites.next,rites.clock+.58f);
    }
    f.act={};f.lift=0;
}
void Fight::actorTimers(Fighter& f)
{
    f.prior=f.root;f.wish={};f.age+=BeatTime;f.hurtAge+=BeatTime;f.healAge+=BeatTime;f.wake.advance(BeatTime);
    f.act.old=f.act.clock;
    if(!f.live())
    {
        f.dead+=BeatTime;f.fall+=BeatTime;
        f.visible=f.descent.mortal?f.descent.residue(f.dead):1-Ease(2.25f,3.43f,f.dead);
        if(f.descent.mortal&&Crossing(f.dead-BeatTime,f.dead,f.descent.fallAt))
        {
            const auto site=f.descent.pose(map,f.root,f.dead,f.dropFrom);
            Notice event{Signal::BodyLand,f.id,-1,f.struckBy,0,-1,site.pos,f.descent.away};
            event.scale=f.root.size;event.amount=f.descent.shock;note(event);
        }
        if(f.traveler()||f.primary())f.visible=1;
        if(!f.visible)f.exists=false;
        f.travelled={};return;
    }
    Decay(f.stun,BeatTime);Decay(f.immune,BeatTime);Decay(f.grace,BeatTime);
    Decay(f.brain.repath,BeatTime);Decay(f.brain.rest,BeatTime);
    Decay(f.brain.retreat,BeatTime);Decay(f.brain.breath,BeatTime);Decay(f.brain.orbit,BeatTime);
    Decay(f.exertion,BeatTime*.57f);
}
void Fight::advance(Fighter& f)
{
    float dt=BeatTime-(std::min)(BeatTime,f.hold);
    Decay(f.hold,BeatTime);
    auto& c=f.act;
    const V here=f.at();
    f.lift=0;
    if(c.busy()&&dt>0)
    {
        const auto& tr=book[c.action];const auto& t=tr.time;
        float elapsed=Rule::Elapse(tr,c.old,dt,c.swift);
        if(f.busy(Action::HeroCharge)&&c.old+dt>t.stepIn&&c.old<t.stepOut)
        {
            float lead=(std::max)(0.f,t.stepIn-c.old);
            float push=(std::min)(dt-lead,(t.stepOut-c.old)/c.rate);
            elapsed=dt+push*(c.rate-1);
        }
        c.clock=(std::min)(c.old+elapsed,t.length+(c.hit?0:t.missLag));
        if(f.blocking()&&c.clock>=t.length){c.clock=std::fmod(c.old+elapsed,t.length);c.old=c.clock;}
        if(!c.locked&&c.cross(t.commit)&&!f.busy(Action::HeroCharge))
        {
            c.locked=true;announce(Signal::Lock,f,c.aim);
        }
        for(size_t p=0;p<tr.passes.size();++p)
        {
            const auto& pass=tr.passes[p];
            if(c.cross(pass.cue))announce(Signal::Cast,f,c.aim,pass.start,0,int(p));
            if(c.cross(pass.start))announce(Signal::PassStart,f,c.aim,pass.start,0,int(p));
        }
    }
    if(f.pull>0)
    {
        float u=Sat(BeatTime/f.pull);
        V wanted=Mix(f.at(),f.pullTo,u);
        f.root.pos=map.halt(f.at(),wanted,radius());Decay(f.pull,BeatTime);
        f.velocity={};
    }
    else if(f.stun<=0&&dt>0)
    {
        if(f.traveler())stepPlayer(f);
        else march(f);
        if(f.wish.sq()>.001f||f.velocity.sq()>.001f)
        {
            float accel=f.traveler()?(f.wish.sq()>.01f?57.f:78.f):f.wolf()?34.f:f.giant?23.f:29.f;
            f.velocity=Approach(f.velocity,f.wish,accel*dt);
            f.root.pos=map.slide(f.at(),f.velocity*dt,radius());
        }
    }
    else if(f.stun>0)f.velocity={};
    if(f.external.sq()>.0004f)
    {
        f.root.pos=map.slide(f.at(),f.external*BeatTime,radius());
        f.external*=std::exp(-BeatTime*7.52f);
    }
    if(f.hop<Jump::End)
    {
        float was=f.hop;
        f.hop=(std::min)(Jump::End,f.hop+BeatTime);
        f.lift=Jump::height(f.hop);
        if(Crossing(was,f.hop,Jump::Push))announce(Signal::JumpOff,f);
        if(Crossing(was,f.hop,Jump::Land))announce(Signal::JumpLand,f);
    }
    else if(!dt&&f.busy())f.lift=(std::max)(0.f,here.z-map.level(here));
    f.root.pos=map.project(f.at())+Up*f.lift;
}
void Fight::resolveSpace()
{
    // Resolve overlaps along a surface tangent. Never snap through a solid or push across a boundary.
    for(int iteration=0;iteration<3;++iteration)for(int i=0;i<Actors;++i)
    {
        auto& a=bodies[i];if(!a.live())continue;
        for(int j=i+1;j<Actors;++j)
        {
            auto& b=bodies[j];if(!b.live()||a.away()||b.away())continue;
            float gapHere=Gap(a.at(),b.at());
            V axis=Toward(a.at(),b.at(),a.dir());
            float space=a.traveler()?b.space().stance:a.giant?2.035f:1.18f;
            if(a.traveler())
            {
                if(a.busy(Action::HeroCharge)&&!a.act.hit&&!a.act.halted&&a.act.clock<book.time(a.act.action).stepOut)continue;
                if(a.busy(Action::HeroPummel)&&a.act.clock<.25f)space=b.giant?1.4f:1.05f;
                if(b.busy(Action::HartHartCharge)&&b.act.clock>Rule::RunAt&&b.act.clock<Rule::RunOff)continue;
                if(b.wolf()&&b.busy())space=b.space().close;
                if(b.pull>0)space=b.space().close;
            }
            else if(b.wolf()&&a.wolf())
                space=1.028f+.38f*(std::abs(a.dir().dot(axis))+std::abs(b.dir().dot(axis)));
            float penetration=space-gapHere;if(penetration<=.0001f)continue;
            float old=Gap(a.prior.pos,b.prior.pos);
            // Ease out of shoulder and pull clinches without a hard teleport.
            penetration=(std::min)(penetration,(std::max)(0.f,old-gapHere)+.029f);
            float share=a.traveler()?(b.pull>0?0.f:b.busy(Action::HartJudgement)||b.busy(Action::HartBeamLeap)?.999f:
                (b.at()-b.prior.pos).flat().dot(axis)<-.0005f?.16f:.95f):a.giant?.08f:.5f;
            a.root.pos=map.slide(a.at(),-axis*(penetration*share),radius())+Up*a.lift;
            b.root.pos=map.slide(b.at(),axis*(penetration*(1-share)),radius())+Up*b.lift;
            if(Gap(a.at(),b.at())<gapHere+penetration-.001f)
            {
                float left=gapHere+penetration-Gap(a.at(),b.at());
                b.root.pos=map.slide(b.at(),axis*left,radius())+Up*b.lift;
                left=gapHere+penetration-Gap(a.at(),b.at());
                if(left>0)a.root.pos=map.slide(a.at(),-axis*left,radius())+Up*a.lift;
            }
        }
    }
    for(auto& f:bodies)if(f.live())
    {
        V delta=(f.at()-f.prior.pos).flat();
        f.travelled=delta/BeatTime;
        f.turn=AngleDelta(f.prior.dir.yaw(),f.dir().yaw())/BeatTime;
        if(!f.away()&&(!f.busy()||f.act.steering||f.blocking())&&f.stun<=0)
        {
            f.steps+=delta.len();
            float stride=f.wolf()?.71f:f.giant?1.52f:f.traveler()?.816f:.99f;
            if(f.steps>=stride){f.steps-=stride;announce(Signal::Step,f,-1,f.travelled.len(),f.brain.step++);}
        }
    }
}
void Fight::finish(Fighter& f)
{
    auto& c=f.act;
    if(!f.busy()||!f.live())return;
    auto motion=c.action;const auto& tr=book[motion];
    if(Ordinary(motion)||How(motion)==Method::Shoulder||How(motion)==Method::Fist)
        for(int p=0;p<int(tr.passes.size());++p)
            if(!c.hits[p]&&c.cross(tr.passes[p].end))announce(Signal::Miss,f,c.aim,0,0,p);
    if(c.clock<tr.time.length+(c.hit?0:tr.time.missLag)||f.blocking())return;
    if(f.wolf())
    {
        auto& b=f.brain;
        bool rush=random()<.168f&&Gap(f.at(),hero().at())<1.83f&&c.hit;
        b.retreat=rush?0:random(.68f,1.203f);
        b.rest=rush?random(.214f,.41f):b.retreat+random(.28f,.609f);
        b.bias=random()>.58f?-b.bias:b.bias;
    }
    else if(!f.traveler())
    {
        auto& b=f.brain;
        b.rest=f.giant?random(.051f,.111f):f.echo()?random(.48f,1.1f):random(.19f,.41f);
        if(motion==Action::HartBeamLeap)rites.awaiting=true;
        if(motion==Action::HartUnseal)stage(Stage::Giant);
    }
    announce(Signal::Release,f,c.aim);
    stop(f);
}
void Fight::step()
{
    if(!valid)return;
    ++tick;clock=float(double(tick)/Pulse::Hz);phase+=BeatTime;
    if(tick%120==0&&events.size()>8192)events.erase(events.begin(),events.begin()+4096);
    impacts.clear();
    commands.tick(BeatTime);
    Decay(groundMark,BeatTime);Decay(denial,BeatTime);Decay(fever,BeatTime);
    for(auto& f:bodies)if(f.exists)actorTimers(f);
    if(finale.running()){lastWord();return;}
    if(outcome()&&scene!=Stage::Won){keys.clear();return;}
    input();
    if(scene==Stage::Pack)stalk();
    if(scene==Stage::Rising||scene==Stage::Giant)ritual();
    if(king().canThink())thinkGuard(king());
    for(int i=Guests;i<Actors;++i)if(bodies[i].canThink())thinkGuard(bodies[i]);
    for(auto& f:bodies)if(f.live())advance(f);
    resolveSpace();
    collide();
    if(king().live()&&king().busy()&&king().giant)cast(king());
    hazardStep();
    settle();
    for(auto& f:bodies)if(f.live())
    {
        // Sample the same displayed times as the actual gloves and blade, including the contact stop.
        const auto& intent=f.act;
        if(intent.busy())f.wake.record(edges,book[intent.action],intent.action,intent.id,
            intent.view(intent.old),intent.view(intent.clock),
            intent.viewRoot(f.prior,intent.old),intent.viewRoot(f.root,intent.clock),BeatTime);
        finish(f);
    }
    result();
}
}
