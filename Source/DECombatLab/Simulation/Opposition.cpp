#include "Simulation/Fight.h"
namespace Demi
{
void Fight::enterPack()
{
    auto& player=hero();const V front=player.dir();
    constexpr float directions[]={-10,76,-88,157};
    for(int j=0;j<4;++j)
    {
        float reach=4.57f+j*.387f;
        V spot{};
        for(int i=0;i<110;++i)
        {
            float angle=directions[j]+(i%2?-1:1)*float((i+1)/2)*13;
            V p=player.at()+YawBy(front,angle*Pi/180)*(reach*(i<28?1:i<56?.753f:i<82?1.39f:.632f));
            if(!map.legal(p)||!routeClear(p,player.at()))continue;
            bool space=true;
            for(int k=0;k<j;++k)if(Gap(p,bodies[Hounds+k].at())<2.345f)space=false;
            if(!space)continue;
            spot=p;break;
        }
        deploy(Hounds+j,Kind::Wolf,spot,Toward(spot,player.at()),1,Rule::Canine);
        auto& wolf=bodies[Hounds+j];
        auto& b=wolf.brain;
        b.bias=j%2?1.f:-1.f;
        b.orbit=random(2.1f,4.8f);b.breath=random(1,3.33f);
        b.range=random(3.49f,5.76f);b.step=j;
        announce(Signal::Arrival,wolf);
    }
    announce(Signal::Bark,bodies[pack.initiator],0,1,1);
}
void Fight::stalk()
{
    const auto& player=hero();
    auto freeLane=[&](const Fighter& w)
    {
        V run=(player.at()-w.at()).flat();
        for(int s=Hounds;s<Guests;++s)
        {
            const auto& other=bodies[s];if(!other.live()||s==w.id)continue;
            V diff=(other.at()-w.at()).flat();
            float t=diff.dot(run)/(std::max)(.001f,run.sq());
            if(t>.01f&&t<.95f&&(diff-run*t).sq()<.899f)return false;
        }
        return true;
    };
    int livingWolves=living(Hounds,Guests);
    if(!livingWolves)return;
    if(!targetable(pack.initiator))pack.initiator=closest(60,false);
    bool first=pack.lead<0,joined=pack.open(clock);
    int chosen=-1,attacking=0;
    float best=-1.e6f;
    for(int i=Hounds;i<Guests;++i)if(bodies[i].live()&&bodies[i].busy())++attacking;
    for(int i=Hounds;i<Guests;++i)
    {
        auto& w=bodies[i];if(!w.canThink())continue;
        auto& b=w.brain;
        float d=gap(i);
        if(b.orbit<=0)
        {
            b.bias=-b.bias;b.range=random(3.57f,5.08f);
            b.orbit=random(2.75f,5.52f);
        }
        if(b.breath<=0&&clock>pack.howl)
        {
            b.breath=random(3.04f,5.41f);pack.howl=clock+.74f;
            announce(Signal::Bark,w,0,.65f,d>4.35f?2:3);
        }
        if((first&&i!=pack.initiator&&phase<2.48f)||(!first&&!joined)||b.rest>0||b.retreat>0||
           clock<pack.next||attacking>=2||d>5.31f||!routeClear(w.at(),player.at()))continue;
        V outward=Toward(player.at(),w.at());
        if(-w.dir().dot(outward)<.54f||!freeLane(w))continue;
        float rank=1.4f-.32f*d-outward.dot(player.dir())*.48f+(std::min)(5.f,(clock-b.last)*.52f)-(i==pack.previous?1.25f:0);
        if(rank>best){best=rank;chosen=i;}
    }
    if(chosen>=0)
    {
        auto& w=bodies[chosen];auto& b=w.brain;
        float d=gap(chosen);V direction=Toward(w.at(),player.at());
        Action a=d<1.88f?(b.attacks%2?Action::WolfRend:Action::WolfSnap):
            d<3.24f?Action::WolfSpring:((b.attacks+chosen)%2?Action::WolfPounce:Action::WolfRushBite);
        float reach=Clamp(d-1.12f,0,a==Action::WolfSnap?.67f:a==Action::WolfRend?.8f:a==Action::WolfSpring?2.64f:4.1f);
        start(w,a,Hero,direction,w.at()+direction*reach);b.cancel();++b.attacks;b.last=clock;
        if(first)pack.lead=clock;
        pack.next=clock+(joined?random(.618f,.934f):2.f);
        pack.previous=chosen;
        announce(Signal::Bark,w,0,1,a==Action::WolfRend||a==Action::WolfPounce?5:4);
    }
    for(int i=Hounds;i<Guests;++i)
    {
        auto& w=bodies[i];if(!w.canThink())continue;
        auto& b=w.brain;float d=gap(i);
        V inward=Toward(w.at(),player.at()),around=inward.right()*b.bias;
        bool leading=first&&i==pack.initiator;
        bool pressing=joined&&b.rest<=0&&clock+.54f>=pack.next&&(pack.previous!=i||livingWolves==1);
        bool flank=joined&&-inward.dot(player.dir())>.52f;
        float range=leading?3.93f:pressing?(flank?2.61f:1.36f):b.range;
        float arc=leading?.78f:pressing?.39f:joined?1.62f:1.232f;
        if((leading&&clock>1.04f)||(pressing&&d<2.3f))arc=.075f;
        V wish=inward*Clamp((d-range)*1.86f,-2.14f,5.44f)+around*arc;
        if(!routeClear(w.at(),player.at()))
        {
            walkTo(w,player.at(),4.94f,1.19f);wish=w.wish;
        }
        else if(b.retreat>0)wish=-inward*2.96f+around*1.31f;
        for(int k=Hounds;k<Guests;++k)if(i!=k&&bodies[k].live())
        {
            V sep=(w.at()-bodies[k].at()).flat();
            wish+=sep.unit()*((std::max)(0.f,2.57f-sep.len())*2.27f);
        }
        if(!map.legal(w.at()+wish.unit()*.66f))wish=inward*1.21f-w.at().flat().unit()*1.317f-around*.81f;
        if(pressing&&d<1.71f&&freeLane(w))wish={};
        if(b.retreat<=0&&!pressing&&d<1.9f&&clock-b.last>1.27f&&joined)b.retreat=random(.51f,.81f);
        w.wish=wish.unit()*((std::min)(wish.len(),5.92f)*Rule::Hurry);
        V facing=w.wish.sq()>5&&w.wish.dot(inward)>-.23f?Mix(inward,w.wish.unit(),.79f):inward;
        w.root.dir=Facing(w.dir(),facing,BeatTime*6.72f);
    }
}
void Fight::thinkGuard(Fighter& f)
{
    auto& b=f.brain;
    V attack=Toward(f.at(),hero().at());float d=gap(f.id);
    float rate=f.giant?Rule::Giant:Rule::Hurry;
    float dash=4.f*rate;
    if(f.giant&&rites.returning)
    {
        walkTo(f,Survey::Home,dash,2.41f);
        f.root.dir=Facing(f.dir(),f.wish,7.5f*BeatTime);return;
    }
    f.root.dir=Facing(f.dir(),attack,(f.giant?7.45f:6.65f)*BeatTime);
    if(f.echo()&&f.age<.18f+.22f*float(f.id-Guests))return;
    if(!routeClear(f.at(),hero().at()))
    {
        walkTo(f,hero().at(),dash,1.1f);
        f.root.dir=Facing(f.dir(),f.wish,12.44f*BeatTime);return;
    }
    bool ready=b.rest<=0;
    float face=f.dir().dot(attack);
    bool extras=f.giant&&living(Guests,Actors)==0&&(rites.packs==2||f.life>(rites.packs?Rule::PackTwo:Rule::PackOne));
    if(extras&&ready&&face>.78f)
    {
        if(b.crowd>=2.65f&&d<=2.45f&&rites.clock>rites.stomp)
        {
            if(special(Action::HartStomp)){b.crowd=0;rites.stomp=rites.clock+9.4f;return;}
        }
        float crossLimit=rites.sweep;
        float lowLimit=d<3.37f?rites.low:1.e6f;
        Action style=b.pattern%3==0?Action::HartAntlerRise:b.pattern%3==1?Action::HartIronBeak:Action::HartTwinFang;
        float limit=style==Action::HartAntlerRise?3.81f:style==Action::HartIronBeak?4.12f:3.41f;
        float formLimit=d<limit?rites.form:1.e6f;
        if(d<=6.4f&&rites.clock>crossLimit&&crossLimit<(std::min)(lowLimit,formLimit)&&rites.next-rites.clock>.27f)
        {
            bool dashFirst=b.manner%2==0;
            if(special(dashFirst?Action::HartRakingDash:Action::HartThornWheel)||special(dashFirst?Action::HartThornWheel:Action::HartRakingDash))
            {
                rites.sweep=rites.clock+random(5.1f,7.87f);
                ++b.manner;return;
            }
            rites.sweep=rites.clock+.51f;
        }
        if(lowLimit<=formLimit&&rites.clock>=lowLimit)
        {
            start(f,Action::HartLowSweep,Hero,attack,f.at());rites.low=rites.clock+random(3.91f,5.27f);
            ++b.attacks;return;
        }
        if(rites.clock>=formLimit)
        {
            start(f,style,Hero,attack,f.at());rites.form=rites.clock+random(2.78f,3.39f);
            ++b.pattern;++b.attacks;return;
        }
    }
    bool high=b.attacks%3==1||(d>3.12f&&f.giant);
    float reach=f.echo()?2.f:f.giant?(high?3.89f:3.17f):high?2.75f:2.42f;
    if(ready&&d<=reach&&face>.836f)
    {
        Action a=f.giant?(high?Action::HartToll:Action::HartReap):(high?Action::GuardToll:Action::GuardReap);
        float travel=f.giant?0:Clamp(d-(f.echo()?1.743f:1.852f),0,book.time(a).travel);
        start(f,a,Hero,attack,f.at()+attack*travel);
        ++b.attacks;return;
    }
    if(d>reach*.92f)
    {
        float limit=(f.giant?3.15f:2.2f);
        walkTo(f,hero().at(),d>limit+1.65f?dash:2.5f*rate,f.space().stance);
        if(d>4.3f&&b.rest>0)f.wish+=attack.right()*(.61f*b.bias);
    }
    else if(b.rest>0&&d>f.space().stance+.24f)
        f.wish=attack.right()*(b.bias*1.86f*rate);
    if(f.echo())for(int i=King;i<Actors;++i)if(bodies[i].live()&&i!=f.id)
    {
        V offset=(f.at()-bodies[i].at()).flat();
        float separation=i==King?2.42f:1.73f;
        if(offset.len()<separation)f.wish+=offset.unit()*((separation-offset.len())*5.3f);
    }
}
void Fight::march(Fighter& f)
{
    auto& c=f.act;if(!c.busy())return;
    auto a=c.action;auto& t=book.time(a);float now=c.clock;
    V target=hero().at();V look=Toward(f.at(),target,f.dir());
    if(Ordinary(a)&&!Lunging(a))
    {
        if(!c.locked)
        {
            c.heading=look;
            f.root.dir=Facing(f.dir(),look,(f.wolf()?6.18f:4.084f)*BeatTime);
        }
        if(c.reach>.0002f)
        {
            float u=Ease(t.stepIn,t.stepOut,now)-Ease(t.stepIn,t.stepOut,c.old);
            f.root.pos=map.slide(f.at(),c.heading*(c.reach*u));
        }
        return;
    }
    if(Lunging(a)||a==Action::HartHartCharge)
    {
        float u=a==Action::HartHartCharge?Rule::ChargeCurve(Ramp(Rule::RunAt,Rule::RunOff,now),.144f):
            a==Action::HartThornWheel?Rule::ChargeCurve(Ramp(Rule::Twist,Rule::Twice,now),.115f):
            Ease(Rule::RushAt,Rule::RushOff,now);
        f.root.dir=Facing(f.dir(),c.heading,BeatTime*6.74f);
        V goal=Mix(c.origin,c.goal,u);
        f.root.pos=map.halt(f.at(),goal);return;
    }
    // A legal take-off and landing may straddle the corner of an island on the
    // bank. Skim its edge in the air, without changing the reticle or the clock.
    auto fly=[&](V point)
    {
        if(map.legal(point))return map.project(point);
        return map.slide(f.at(),point-f.at());
    };
    if(a==Action::HartStormRift||a==Action::HartBeamLeap)
    {
        float u=Ramp(Rule::Spring,Rule::Plant,now);
        if(now<=Rule::Plant+BeatTime)
        {
            V p=Mix(c.origin,c.goal,u);
            if(a==Action::HartBeamLeap)p+=c.pivot*(4*u*(1-u));
            f.root.pos=fly(p);
        }
        f.lift=Rule::Arch(u,Rule::RetreatRise);
        if(now<=Rule::Align)c.heading=Toward(f.at(),target,c.heading);
        f.root.dir=Facing(f.dir(),c.heading,BeatTime*6.284f);
        if(c.cross(Rule::Spring))announce(Signal::JumpOff,f);
        if(c.cross(Rule::Plant))announce(Signal::JumpLand,f);
        return;
    }
    if(a==Action::HartNightfall)
    {
        if(now<=Rule::Stay)
        {
            c.goal=target;
            c.heading=Toward(c.origin,c.goal,c.heading);
        }
        float u=Ease(Rule::Lift+.13f,Rule::Drop,now);
        if(now<=Rule::Drop+BeatTime)f.root.pos=fly(Mix(c.origin,c.goal,u));
        f.lift=Rule::Flight(now);f.root.dir=Facing(f.dir(),c.heading,BeatTime*4.92f);
        if(c.cross(Rule::Lift))announce(Signal::JumpOff,f);
        if(c.cross(Rule::Drop))announce(Signal::JumpLand,f);
        return;
    }
    if(a==Action::HartJudgement)
    {
        rites.ray=YawBy(c.heading,Tau*Ramp(Rule::Caution,Rule::Caution+Rule::Circuit,now)*rites.turn);
        f.root.dir=Facing(f.dir(),c.heading,BeatTime*4.64f);return;
    }
    if(a!=Action::HartUnseal&&now<t.open&&(a!=Action::HartStomp||now<.31f))
        f.root.dir=Facing(f.dir(),look,BeatTime*4.54f);
}
}
