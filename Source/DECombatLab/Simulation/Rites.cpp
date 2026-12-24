#include "Simulation/Fight.h"
#include "Motion/Warning.h"
#include <iterator>
namespace Demi
{
namespace
{
struct Beat{Action action;float delay;};
constexpr Beat Prelude[]={{Action::HartFireFlask,7},{Action::HartStormRift,7},{Action::HartJudgement,11}};
constexpr Beat Passage[]={{Action::HartFireFront,8},{Action::HartStormRift,10},{Action::HartJudgement,11},
    {Action::HartFireFlask,8},{Action::HartStormRift,8}};
constexpr Beat Coda[]={{Action::HartNightfall,8},{Action::HartStormRift,7},{Action::HartFireFront,9},{Action::HartJudgement,11},
    {Action::HartFireFlask,8},{Action::HartNightfall,8},{Action::HartStormRift,8},
    {Action::HartFireFront,9},{Action::HartJudgement,11}};
inline float BottleTime(float gap){return (std::max)(1.1f,gap*.166f);}
}
void Fight::shift()
{
    Fighter& k=king();
    stop(k,true);
    k.giant=true;k.life=k.maximum=Rule::Second;
    k.stun=k.hold=k.pull=k.immune=k.brain.rest=k.lift=0;
    k.external={};k.wake.clear();k.root.pos=map.project(k.at());
    k.brain.pattern=int(random(0,3));k.brain.manner=int(random(0,2));k.brain.crowd=0;
    rites={};rites.next=1.725f;rites.charge=random(10.31f,14.66f);
    stage(Stage::Rising);
    start(k,Action::HartUnseal,Hero,k.dir(),k.at());
    announce(Signal::Shift,k,Hero,1.5f,Rule::Second);
}
bool Fight::arrange()
{
    float bearing=random(0,Tau);
    for(int i=0;i<3;++i)
    {
        bool found=false;
        for(int j=0;j<84;++j)
        {
            float a=bearing+Tau*float(i)/3+(j%2?-1.f:1.f)*float((j+1)/2)*.227f;
            V p=hero().at()+Face(a)*(j<20?4.25f+i*.39f:j<42?5.68f:j<60?3.84f:7.82f);
            if(!map.legal(p)||Gap(p,king().at())<2.5f)continue;
            bool open=true;
            for(const auto& h:hazards)if(h.kind==Risk::Bottle&&Gap(h.target,p)<Rule::Oil+.32f)open=false;
            for(int m=0;m<i;++m)if(Gap(p,rites.sites[m])<2.2f)open=false;
            if(!open)continue;
            rites.sites[i]=map.project(p);found=true;break;
        }
        if(!found)return false;
    }
    return true;
}
void Fight::summon()
{
    for(V p:rites.sites)if(Gap(p,hero().at())<1.69f||Gap(p,king().at())<1.5f)
    {
        if(!arrange())return;
        break;
    }
    for(int n=0;n<3;++n)
    {
        V p=rites.sites[n];int i=Guests+n;
        deploy(i,Kind::Echo,p,Toward(p,hero().at()),1,Rule::Echo);
        auto& e=bodies[i];e.brain.rest=.54f+n*.32f;e.brain.attacks=n;
        e.brain.bias=n%2?-1.f:1.f;
        announce(Signal::Arrival,e,Hero,0,n);
    }
    ++rites.packs;rites.phrase=0;rites.next=rites.clock+6;rites.breath=rites.next;
}
void Fight::ritual()
{
    auto& r=rites;auto& f=king();
    r.clock+=BeatTime;r.returning=false;
    if(scene==Stage::Rising)
    {
        f.root.size=Mix(Rule::SentrySize,Rule::KingSize,Ease(.05f,1.09f,r.clock));return;
    }
    const bool late=f.life<Rule::PackTwo;
    if(late&&!f.wings){f.wings=true;announce(Signal::Shift,f,Hero,1.22f,2);}
    bool crowded=gap(King)<2.29f&&f.stun<=0&&(!f.busy()||Ordinary(f.act.action));
    f.brain.crowd=crowded?f.brain.crowd+BeatTime:(std::max)(0.f,f.brain.crowd-4*BeatTime);
    if(r.secondWave&&r.clock>=r.front){r.secondWave=false;addFront(true);}
    if(!f.canThink())return;
    int copies=living(Guests,Actors);
    bool fire=false,lines=false;
    for(const auto& h:hazards)
    {
        fire|=h.kind==Risk::Bottle;lines|=h.line();
    }
    int due=f.life<=Rule::PackTwo?2:f.life<=Rule::PackOne?1:0;
    bool call=due>r.packs;
    bool clearForRay=!(copies||fire||lines||r.secondWave);
    if(r.awaiting)
    {
        r.awaiting=false;
        if(!call&&clearForRay&&Gap(f.at(),Survey::Home)<.01f&&Gap(hero().at(),Survey::Home)>=Rule::Crown-.005f)
        {
            if(special(Action::HartJudgement))return;
        }
        r.next=r.clock+1.3f;
    }
    if(r.clock<r.breath||r.clock<r.hold||lines||r.secondWave)return;
    if(call&&copies)return;
    if(!call&&!copies&&!fire&&r.clock>=r.charge&&(r.packs<2||r.diving))
    {
        if(special(Action::HartHartCharge))
        {
            r.charge=r.clock+random(17.1f,22.8f);r.next=(std::max)(r.next,r.clock+2.59f);return;
        }
        r.charge=r.clock+.68f;
    }
    if(!call&&r.clock<r.next)return;
    const auto select=[&](const auto& sequence){return sequence[r.phrase%std::size(sequence)];};
    Beat plan=r.packs==0?select(Prelude):r.packs==1?select(Passage):select(Coda);
    if(call)plan={Action::HartEchoCall,6};
    else if(r.packs>=2&&!r.diving)
    {
        if(!late||copies)return;
        plan=Coda[0];
    }
    bool beam=plan.action==Action::HartJudgement;
    if(beam&&clearForRay&&Gap(f.at(),Survey::Home)>12.99f&&Gap(hero().at(),Survey::Home)>Rule::Crown&&r.retreat<4.8f)
    {
        r.retreat+=BeatTime;r.returning=true;return;
    }
    bool allowed=(!beam||clearForRay)&&(plan.action!=Action::HartFireFlask||!fire);
    if(allowed&&special(beam?Action::HartBeamLeap:plan.action))
    {
        ++r.specials;r.attempts=0;r.retreat=0;
        if(call)return;
        ++r.phrase;
        float action=book.time(plan.action).length;
        if(beam)action+=book.time(Action::HartBeamLeap).length;
        if(plan.action==Action::HartStormRift)action=Rule::Strike+1.29f;
        if(plan.action==Action::HartFireFront)action=.725f+2.04f;
        if(plan.action==Action::HartFireFlask)action=.805f+BottleTime(gap(King));
        r.next=r.clock+action+(std::max)(0.f,plan.delay-action)*.15f;
    }
    else
    {
        r.hold=r.clock+.49f;
        if(!call&&++r.attempts>=3)
        {
            r.attempts=0;r.retreat=0;
            if(!beam||Gap(f.at(),Survey::Home)>13||!clearForRay||Gap(hero().at(),Survey::Home)<Rule::Crown)
                ++r.phrase;
            r.next=r.clock+1.05f;
        }
    }
}
bool Fight::special(Action a)
{
    if(How(a)==Method::None)return false;
    auto& f=king();if(!f.canThink())return false;
    V at=f.at(),target=hero().at(),to=Toward(at,target),goal=at,bend{};
    if(a==Action::HartEchoCall&&!arrange())return false;
    if(a==Action::HartStormRift)
    {
        bool good=false;
        for(int i=0;i<26;++i)
        {
            V away=YawBy(-to,(i%2?-1.f:1.f)*float((i+1)/2)*.185f);
            V p=at+away*(i<13?7.76f:6.88f);
            if(!map.legal(p)||!routeClear(at,p)||!routeClear(p,target)||Gap(p,target)<6.9f)continue;
            if(std::abs(map.level(at)-map.level(p))>1.55f)continue;
            goal=map.project(p);good=true;break;
        }
        if(!good)return false;
    }
    if(a==Action::HartBeamLeap)
    {
        goal=map.project(Survey::Home);
        float length=Gap(goal,at);
        if(Gap(target,goal)<Rule::Crown||length>13||!routeClear(at,goal))return false;
        for(int i=0;i<16;++i)if(!map.legal(goal+Face(i*Tau/16.f)*2.55f))return false;
        V run=Toward(at,goal);
        V local=(target-at).flat();float projection=local.dot(run);
        if(projection>0&&projection<length&&(local-run*projection).sq()<5.5225f)
        {
            V axis=run.right()*(local.dot(run.right())>0?-1.f:1.f);
            float width=(std::max)(2.17f,std::sqrt(.5f*length*Rule::Crown)+.23f);
            bool clear=false;
            for(float side:{1.f,-1.f})
            {
                bend=axis*(width*side);
                V old=at;clear=true;
                for(int n=1;n<=24;++n)
                {
                    float u=n/24.f;
                    V loc=Mix(at,goal,u)+bend*(4*u*(1-u));
                    if(!routeClear(old,loc)||Gap(loc,target)<(std::min)(Rule::Crown,Gap(target,at))-.01f){clear=false;break;}
                    old=loc;
                }
                if(clear)break;
            }
            if(!clear)return false;
        }
    }
    if(a==Action::HartJudgement)
    {
        rites.turn=1;
        to=-to.right();rites.ray=to;
        goal=map.project(at+to*(Rule::AxePost*f.root.size));
        if(!map.legal(goal)||!routeClear(at,goal))return false;
    }
    if(a==Action::HartNightfall)
    {
        if(!routeClear(at,target)||living(Guests,Actors))return false;
        goal=target;
    }
    if(a==Action::HartStomp)goal=map.project(at+f.dir()*.73f+f.dir().right()*.49f);
    if(a==Action::HartHartCharge)
    {
        if(Gap(at,target)>Rule::Lane-.85f||Gap(at,target)<1||!routeClear(at,target))return false;
        bool found=false;
        for(float angle:{.28f,-.28f,.18f,-.18f,.09f,-.09f,0.f})
        {
            V lane=YawBy(to,angle);
            if(std::abs(lane.right().dot(target-at))>Rule::Girth*.94f)continue;
            V p=at+lane*Rule::Lane;
            if(!routeClear(at,p))continue;
            goal=map.project(p);to=lane;found=true;break;
        }
        if(!found)return false;
    }
    if(Lunging(a))
    {
        // Plan an actual iron intersection against a stationary player. Never follow the player after commit.
        bool dash=a==Action::HartRakingDash;
        float length=dash?Rule::RushSpan:Rule::TwirlSpan;
        const auto& tr=book[a];
        Body body=Standing(hero().root);
        bool found=false;
        for(int i=0;i<32&&!found;++i)
        {
            float angle=(i%2?1.f:-1.f)*(.23f+.055f*(i/2));
            V course=YawBy(to,angle);
            if(!routeClear(at,at+course*length))continue;
            float nearest=(target-at).dot(course);
            if(Gap(target,at+course*Clamp(nearest,0,length))<Rule::Crown-.025f)continue;
            for(float t=tr.time.open;t<tr.time.shut;t+=.011f)
            {
                float u=dash?Ease(Rule::RushAt,Rule::RushOff,t):Rule::ChargeCurve(Ramp(Rule::Twist,Rule::Twice,t),.115f);
                Root test{map.project(at+course*(length*u)),course,f.root.size};
                Contact c;
                if(!Overlaps(edges.profiles,tr.shape,tr.at(t).world(test),body,test.size,c))continue;
                to=course;goal=map.project(at+course*length);found=true;break;
            }
        }
        if(!found)return false;
    }
    start(f,a,Hero,to,goal);f.act.pivot=bend;
    return true;
}
void Fight::cast(Fighter& f)
{
    auto& c=f.act;
    if(!f.busy()||Ordinary(c.action))return;
    const auto action=c.action;const auto& t=book.time(action);
    float now=c.clock;
    if(action==Action::HartJudgement&&now>=Rule::Caution&&now<=Rule::Caution+Rule::Circuit&&!c.hit)
    {
        V d=(hero().at()-c.goal).flat();
        if(std::abs(d.dot(rites.ray.right()))<=Rule::RayHalf&&d.sq()<=Rule::RayReach*Rule::RayReach&&routeClear(c.goal,hero().at()))
        {
            hurtHero(action,Rule::Violet,hero().at()+Up*.83f,d.unit(),c.id);c.hit=true;
        }
    }
    if(action==Action::HartHartCharge&&now>=Rule::RunAt&&now<=Rule::RunOff&&!c.hit)
    {
        V nose=c.heading*Rule::RushLead,offset=hero().at()-f.at()-nose;
        if(offset.flat().sq()<=Rule::Girth*Rule::Girth&&routeClear(f.at(),hero().at()))
        {
            V side=c.heading.right()*(offset.dot(c.heading.right())>0?1.f:-1.f);
            V force=(c.heading*.56f+side*.87f).unit();
            hurtHero(action,Rule::Charge,hero().at()+Up*.95f,force,c.id,Charged|Ground);
            c.hit=true;
        }
    }
    if(action==Action::HartNightfall&&c.cross(Rule::Stay))announce(Signal::Lock,f,Hero);
    if(action==Action::HartStormRift&&c.cross(Rule::Align))announce(Signal::Lock,f,Hero);
    if(!c.cross(t.open))return;
    c.released=true;
    announce(Signal::Burst,f,Hero,t.open);
    if(action==Action::HartStomp)
    {
        if(Gap(c.goal,hero().at())<=Rule::Heel&&hero().lift<=Rule::Ankle&&routeClear(c.goal,hero().at()))
            hurtHero(action,Rule::Trample,c.goal,Toward(c.goal,hero().at()),c.id);
    }
    if(action==Action::HartNightfall)
    {
        rites.diving=true;
        if(Gap(c.goal,hero().at())<=Rule::Crater&&routeClear(c.goal,hero().at()))
            hurtHero(action,Rule::Landing,c.goal,Toward(c.goal,hero().at()),c.id);
    }
    if(action==Action::HartEchoCall)summon();
    if(action==Action::HartFireFlask)
    {
        Hazard h;h.kind=Risk::Bottle;h.action=action;h.id=++wave;h.cast=c.id;
        const Travel throwMotion=f.motion();
        h.origin=throwMotion.pose(book,throwMotion.portion(t.open)).offhand;
        if(Gap(h.origin,f.at())>4||h.origin.z<f.at().z+.5f)h.origin=f.at()+Up*3.76f-f.dir().right()*1.18f;
        h.at=h.was=h.origin;h.target=map.project(hero().at());h.heading=Toward(h.at,h.target);
        h.width=Rule::Oil;h.arm=BottleTime(gap(King));h.end=h.arm+5.f;h.next=h.arm+.5f;
        hazards.push_back(h);
    }
    if(action==Action::HartStormRift)
    {
        for(int i=0;i<(f.life<Rule::PackTwo?3:1);++i)
        {
            Hazard h;h.kind=i?Risk::Fork:Risk::Front;h.action=action;h.id=++wave;h.cast=c.id;
            h.origin=h.at=h.was=map.project(f.at()+c.heading*Rule::WaveLead);h.heading=Rule::WaveCourse(c.heading,i);
            h.width=Rule::WaveWidth(i);h.speed=Rule::WavePace;h.end=Rule::WaveSeconds;
            hazards.push_back(h);
        }
    }
    if(action==Action::HartFireFront)addFront(false);
}
}
