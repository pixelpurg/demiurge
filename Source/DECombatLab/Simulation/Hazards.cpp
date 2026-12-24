#include "Simulation/Fight.h"
#include "Motion/Warning.h"
#include "Motion/Handwork.h"
namespace Demi
{
void Fight::missile(Fighter& f)
{
    auto& c=f.act;
    Hazard h;
    bool hook=c.action==Action::HeroChainHook;
    h.kind=hook?Risk::Hook:Risk::Iron;h.action=c.action;h.id=++wave;
    h.source=Hero;h.cast=c.id;h.width=hook?.089f:.128f;h.speed=hook?22.f:19.85f;
    Frame release=f.motion().pose(book,1);
    h.origin=Flight::release(release.offhand,f.dir(),hook);
    if((h.origin-f.at()).sq()>6||h.origin.z<f.at().z+.72f)
        h.origin=f.at()+Up*1.34f+f.dir()*.68f-f.dir().right()*.325f;
    h.was=h.at=h.origin;
    float reach=hook?Rule::Hook:Rule::Hammer;
    V mark=f.at()+c.heading*Clamp(c.reach,1.65f,reach);
    h.heading=Toward(h.origin,mark,c.heading);
    float along=(h.origin-f.at()).dot(h.heading);
    float perp=(h.origin-f.at()).dot(h.heading.right());
    float distance=std::sqrt((std::max)(0.f,reach*reach-perp*perp))-along;
    h.target=h.origin+h.heading*distance;
    float aim=map.level(mark)+(hook?1.19f:1.319f);
    if(targetable(c.aim)&&bodies[c.aim].wolf())aim=map.level(mark)+.91f;
    float fraction=Clamp(Gap(mark,h.origin)/distance,.095f,1);
    h.target.z=h.origin.z+Clamp((aim-h.origin.z)/fraction,-.72f*distance,.53f*distance);
    h.end=distance/h.speed;
    c.released=true;
    hazards.push_back(h);
}
void Fight::addFront(bool second)
{
    for(int j=0;j<24;++j)
    {
        V face=Face(random(0,Tau));if(second&&markDir.dot(face)>.4f)continue;
        V p=hero().at()-face*4.35f,edge=face.right()*(j<16?Rule::Span*.5f:3.f);
        if(!routeClear(p,hero().at())||!map.legal(hero().at()+face*1.2f)||!map.legal(p-edge)||!map.legal(p+edge))continue;
        Hazard h;h.kind=Risk::Fire;h.action=Action::HartFireFront;h.id=++wave;h.cast=second?++serial:king().act.id;
        h.origin=h.was=h.at=map.project(p);h.heading=markDir=face;
        h.width=Rule::Span;h.arm=1.2f;h.speed=6;h.end=h.arm+4.41f;
        hazards.push_back(h);
        if(!second&&king().life<Rule::PackTwo&&(rites.specials%2==0||random()<.55f))
        {
            rites.secondWave=true;rites.front=rites.clock+3.62f;
        }
        if(second)announce(Signal::Cast,king(),Hero,1.2f,1);
        return;
    }
}
void Fight::hazardStep()
{
    auto& p=hero();
    for(auto& h:hazards)
    {
        if(h.age>=h.end)continue;
        float old=h.age;h.age=(std::min)(h.end,h.age+BeatTime);
        h.was=h.at;
        if(h.shot())
        {
            float u=Sat(h.age/h.end);bool hook=h.kind==Risk::Hook;
            h.at=Mix(h.origin,h.target,u)+Up*Rule::Arch(u,Gap(h.origin,h.target)*(hook?.018f:.048f));
            if(!routeClear(h.was,h.at)||h.at.z<map.level(h.at)+.057f)
            {
                h.age=h.end;
                continue;
            }
            float soonest=2;
            int victim=-1;Contact hit;
            for(int i=1;i<Actors;++i)if(targetable(i))
            {
                auto travel=bodies[i].motion();
                if(Gap(h.at,bodies[i].at())>3.1f)continue;
                float prev=0;
                for(int s=0;s<=8;++s)
                {
                    float part=s/8.f;Contact checkHit;
                    auto meets=[&](float time,Contact& contact)
                    {
                        V at=Mix(h.was,h.at,time);
                        return Segment(at,at,travel.target(book,time),h.width,11,0,contact);
                    };
                    if(!meets(part,checkHit)){prev=part;continue;}
                    for(int k=0;k<8;++k)
                    {
                        float middle=.5f*(part+prev);
                        Contact sample;
                        if(meets(middle,sample)){part=middle;checkHit=sample;}else prev=middle;
                    }
                    if(part<soonest){soonest=part;victim=i;hit=checkHit;}
                    break;
                }
            }
            if(victim>=0)
            {
                hit.velocity=(h.at-h.was)/BeatTime;hit.at=book[h.action].time.open+old+BeatTime*soonest;
                queue(Hero,victim,h.action,h.cast,0,hit,soonest,0,hook?Grab:0);
                h.touched=true;h.age=h.end;
            }
            continue;
        }
        if(h.kind==Risk::Bottle)
            h.at=Mix(h.origin,h.target,h.progress())+Up*Rule::Arch(h.progress(),2.83f+.06f*Gap(h.origin,h.target));
        if(Crossing(old,h.age,h.arm))
        {
            Notice info{Signal::Armed,h.source,Hero,h.action,h.id,-1,h.at,h.heading};
            info.take=h.cast;info.amount=h.width;note(info);
        }
        if(h.kind==Risk::Bottle)
        {
            bool in=Gap(h.target,p.at())<=Rule::Oil&&routeClear(h.target,p.at());
            if(Crossing(old,h.age,h.arm)&&in&&p.lift<.63f)
                hurtHero(h.action,Rule::Direct,p.at(),Up,h.cast);
            if(h.age+.00001f>=h.next&&h.count<10)
            {
                ++h.count;h.next=h.arm+.5f*(h.count+1);
                if(in&&p.lift<.005f)hurtHero(h.action,Rule::Burn,p.at(),Up,h.cast,Ground|Glance);
            }
            continue;
        }
        if(!h.line()||h.age<h.arm)continue;
        float travel=(h.age-h.arm)*h.speed;
        h.at=map.project(h.origin+h.heading*travel);
        if(h.touched||p.lift>Rule::Ankle)continue;
        V relative=p.at()-h.origin;
        float run=relative.dot(h.heading),across=relative.dot(h.heading.right());
        if(std::abs(across)>h.width*.5f+Rule::WaveMargin||run<-.12f||std::abs(run-travel)>.32f)continue;
        V start=h.origin+h.heading.right()*across;
        if(!routeClear(start,p.at()))continue;
        int cost=h.kind==Risk::Front?Rule::Thunder:h.kind==Risk::Fork?Rule::Fork:Rule::Steam;
        hurtHero(h.action,cost,p.at()+Up*.18f,h.heading,h.cast);
        for(auto& z:hazards)if(z.line()&&z.cast==h.cast)z.touched=true;
    }
    for(const auto& h:hazards)if(h.age>=h.end)
    {
        Notice info{h.shot()&&!h.touched?Signal::Miss:Signal::Dissolve,h.source,-1,h.action,h.id,-1,h.at,h.heading};
        info.take=h.cast;note(info);
    }
    hazards.erase(std::remove_if(hazards.begin(),hazards.end(),[](const auto& h){return h.age>=h.end;}),hazards.end());
}
}
