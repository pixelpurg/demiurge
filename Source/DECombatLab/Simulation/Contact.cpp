#include "Simulation/Fight.h"
namespace Demi
{
bool Fight::interruptible(const Fighter& f)const
{
    if(!f.live()||!f.busy()||f.braced()||f.away()||f.stun>0)return false;
    const auto& c=f.act;
    return c.clock+.000002f<book.time(c.action).open&&c.action!=Action::HartBeamLeap;
}
void Fight::queue(int source,int target,Action action,int castId,int pass,Contact event,float fraction,int value,int flags)
{
    impacts.push_back({Sat(fraction)*BeatTime,source,target,castId,pass,flags,value,action,event,
                       bodies[source].stamp,bodies[target].stamp});
}
void Fight::hurtHero(Action action,int value,V at,V normal,int number,int flags,float fraction)
{
    Contact c;c.normal=normal;c.point=at;c.at=king().act.clock;
    queue(King,Hero,action,number,0,c,fraction,Rule::Hazard(value,hero().storm()),flags);
}
void Fight::collide()
{
    Stroke stroke{edges,book,map};
    for(auto& f:bodies)
    {
        auto& c=f.act;
        if(!f.live()||!f.busy()||c.old>=c.clock)continue;
        if(c.action==Action::HeroHeroicLeap&&c.cross(book.time(c.action).open))
        {
            for(int i=1;i<Actors;++i)if(targetable(i))
            {
                const auto& b=bodies[i];
                if(b.lift>.18f||Gap(b.at(),c.goal)>Rule::Nova+(b.giant?Rule::SafeReach:0.f)||!routeClear(c.goal,b.at()))continue;
                Contact hit;hit.at=book.time(c.action).open;
                hit.normal=Toward(c.goal,b.at());hit.point=b.at()-hit.normal*.19f+Up*.29f;
                hit.velocity=hit.normal*6.5f+Up*2.3f;
                queue(Hero,i,c.action,c.id,0,hit,f.motion().portion(hit.at));
            }
            continue;
        }
        if(!Ordinary(c.action)&&How(c.action)!=Method::Fist&&How(c.action)!=Method::Shoulder)continue;
        if(c.action==Action::HeroCharge&&c.hit)continue;
        const auto& tr=book[c.action];
        if(c.clock<tr.time.open||c.old>tr.time.shut)continue;
        Travel travel=f.motion();
        for(int p=0;p<int(tr.passes.size());++p)
        {
            if(c.clock<tr.passes[p].start||c.old>tr.passes[p].end)continue;
            for(int i=f.traveler()?1:0;i<(f.traveler()?Actors:1);++i)
            {
                const auto& victim=bodies[i];
                if(!victim.live()||victim.busy(Action::HartUnseal)||(c.hits[p]&(1u<<i)))continue;
                if(f.traveler()&&c.action==Action::HeroCharge&&c.aim>=0&&c.aim!=i)continue;
                if(Gap(f.at(),victim.at())>8)continue;
                Contact contact;
                if(stroke.meet(travel,victim.motion(),p,contact))
                    queue(f.id,i,c.action,c.id,p,contact,travel.portion(contact.at));
            }
        }
    }
}
void Fight::flinch(Fighter& f,int source,V at,V impulse,int loss,float power,Action move)
{
    if(f.live()&&f.hurtAge<.047f&&f.lastLoss>loss)return;
    f.wound=at;f.lastSource=source;f.lastLoss=loss;f.struckBy=move;
    f.impulse=impulse;f.recoil=power;f.hurtAge=0;
    bool left=f.dir().right().dot(impulse)>0;
    f.reflex=f.wolf()?(left?Action::WolfFlinchLeft:Action::WolfFlinchRight):
             (left?Action::HeroFlinchLeft:Action::HeroFlinchRight);
    announce(Signal::Recoil,f,source,power,loss);
}
void Fight::stumble(Fighter& f,float stun)
{
    if(f.stun>0||f.immune>0||f.braced()||!f.live())return;
    float amount=stun*(f.giant?.40f:1);
    f.stun=amount;f.immune=amount+Rule::Immunity;f.grace=amount;
    stop(f,true);
    f.reflex=f.wolf()?Action::WolfStagger:Action::HeroStagger;
    f.hurtAge=0;f.brain.rest=amount;f.velocity={};
    if(f.traveler()){commands.pending={};commands.queuedJump=0;commands.placing=false;}
    announce(Signal::Stun,f,f.lastSource,amount);
}
void Fight::deliver(const PendingHit& hit)
{
    auto& f=bodies[hit.from];auto& v=bodies[hit.to];
    if(v.stamp!=hit.targetGeneration||f.stamp!=hit.sourceGeneration)return;
    const auto a=hit.move;
    const auto& tr=book[a];
    const auto& touch=hit.event;
    const bool hazard=(hit.flags&Ground)!=0;
    const bool tied=f.act.id==hit.id&&f.busy(a);
    auto& c=f.act;
    int amount=hit.loss,flags=hit.flags;
    bool block=false;
    if(!hazard)
    {
        if(tied)
        {
            if(c.hits[hit.pass]&&(a==Action::HeroCharge||a==Action::HeroPummel))return;
            if(a==Action::HeroCrosscut)
            {
                if(hit.pass==0)c.first[hit.to]=v.stamp;
                else if(hit.pass==1&&(c.hits[0]&(1u<<hit.to))&&c.first[hit.to]==v.stamp)c.cleanCross=true;
            }
            c.hits[hit.pass]|=1u<<hit.to;
            c.hit=true;
            if(c.cleanCross&&hit.pass==1&&(c.hits[0]&(1u<<hit.to))&&c.first[hit.to]==v.stamp)flags|=Linked;
            if(fever>0&&Cleave(a))c.swift=true;
        }
        if(f.traveler())
        {
            Rule::Roll r=Rule::Attack(a,v.life,v.maximum,v.giant,fever>0,seed,hit.id,hit.pass,v.id);
            if(r.critical)flags|=Critical;
            amount=r.total;
        }
        else
        {
            block=v.blocking()&&SameSide(f.at(),v.at(),v.dir(),.035f);
            amount=Rule::AgainstPlate(tr,f.echo(),block,v.storm());
            if(block)flags|=Blocked;
        }
    }
    if(!SameSide(f.at(),v.at(),v.dir()))flags|=Flank;
    bool interrupt=a==Action::HeroPummel&&interruptible(v);
    if(interrupt)flags|=Interrupt;
    if(amount>=v.life)flags|=Closing;
    if(amount>=45||a==Action::HeroExecutioner||a==Action::HartToll||a==Action::GuardToll)flags|=Solid;
    Notice n{block?Signal::Deflect:Signal::Contact,f.id,v.id,a,amount,hit.pass,touch.point,touch.normal,touch.velocity};
    n.amount=tr.time.stop;n.clock=touch.at;n.since=hit.when;n.take=hit.id;
    n.empoweredBlow=a==Action::HeroExecutioner&&amount>0&&StrikePower(a,v.life,v.maximum)>Describe(a).power;
    n.detail=flags;n.scale=f.root.size;
    note(n);
    if(amount>0)
    {
        v.life=(std::max)(0,v.life-amount);n.what=Signal::Damage;n.amount=float(v.life);note(n);
    }
    V direction=Toward(f.at(),v.at(),touch.normal);
    V impact=touch.velocity.sq()>.0001f?Mix(direction,touch.velocity.unit(),.76f).unit():Mix(direction,touch.normal,.72f).unit();
    if(!v.life&&amount>0&&f.traveler()&&(v.wolf()||v.echo()))
    {
        Root base=v.root;base.pos=map.project(v.at());
        v.descent.choose(map,base,f.at(),touch.point,touch.velocity,impact,
            (std::max)(0.f,v.at().z-base.pos.z),a,v.wolf(),(flags&Critical)!=0,tick*17+v.stamp);
    }
    if(!(flags&Glance))
    {
        float strength=Sat(.28f+float(amount)*.011f+(flags&Solid?.28f:0));
        flinch(v,f.id,touch.point,impact,amount,strength*(block?.39f:1.f)*(v.giant?.84f:1),a);
    }
    if(!hazard&&!Projectile(a)&&tied)
    {
        float hold=tr.time.stop;
        if(f.storm())hold=.011f;
        if(f.wolf())hold=(std::min)(hold,.026f);
        if(hold>0&&f.hold<.00001f)
        {
            f.hold=hold;
            if(Ordinary(a))c.seat(f.motion(),touch.at);
            n.what=Signal::Stop;n.amount=hold;note(n);
        }
        if(f.traveler()&&!v.braced()&&(!v.busy()||Ordinary(v.act.action)))
            v.hold=(std::max)(v.hold,(std::min)(hold*.58f,.045f));
        if(!f.traveler()&&v.blocking())v.hold=(std::max)(v.hold,.014f);
    }
    if(!v.life||v.braced())return;
    if(a==Action::HeroCharge||a==Action::HeroStormHammer)
        stumble(v,a==Action::HeroCharge?Rule::CutStun:Rule::HammerStun);
    if(a==Action::HeroChainHook)
    {
        if(v.anchored())commands.message(Denied::Anchored,Skill::ChainHook);
        else
        {
            V destination=f.at()+direction*v.space().stance;
            V safe=map.halt(v.at(),destination,radius());
            if(Gap(safe,f.at())>=v.space().close&&Gap(f.at(),v.at())>v.space().stance)
            {
                stop(v,true);
                v.pull=Clamp(Gap(v.at(),safe)/21.14f,.159f,.577f);
                v.pullTo=safe;v.velocity={};v.brain.rest=v.pull+.15f;v.external={};
                n.what=Signal::Pull;n.amount=v.pull;n.at=safe;note(n);
            }
        }
    }
    if(interrupt)
    {
        stop(v,true);v.brain.rest=.44f;
        v.hold=(std::max)(v.hold,.064f);
    }
    if(flags&Charged)
    {
        stumble(v,.72f);v.external=touch.normal*24.38f;
    }
    if(!hazard&&!v.giant&&f.traveler()&&!Projectile(a)&&a!=Action::HeroCharge)
    {
        float push=a==Action::HeroExecutioner?2.65f:a==Action::HeroReapingCircle?1.68f:Basic(a)?.43f:.68f;
        if(!v.busy()||v.stun>0)v.external+=direction*push;
    }
}
void Fight::settle()
{
    constexpr float same=.000002f;
    std::sort(impacts.begin(),impacts.end(),[](const auto& a,const auto& b)
    {
        if(a.when!=b.when)return a.when<b.when;
        if(a.from!=b.from)return a.from<b.from;
        if(a.to!=b.to)return a.to<b.to;
        if(a.id!=b.id)return a.id<b.id;
        return a.pass<b.pass;
    });
    // Resolve trades from a snapshot. An interruption never retroactively recalls a released projectile.
    for(size_t first=0;first<impacts.size();)
    {
        size_t end=first+1;
        while(end<impacts.size()&&impacts[end].when<=impacts[first].when+same)++end;
        bool allowed[Actors]{};int active[Actors]{};
        for(int i=0;i<Actors;++i)
        {
            allowed[i]=bodies[i].live()&&!bodies[i].busy(Action::HartUnseal);
            active[i]=bodies[i].act.id;
        }
        for(size_t j=first;j<end;++j)
        {
            const auto& q=impacts[j];
            if(!allowed[q.to])continue;
            if(!(q.flags&Ground)&&!Projectile(q.move)&&(!allowed[q.from]||active[q.from]!=q.id))continue;
            deliver(q);
        }
        if(king().exists&&!king().giant&&king().life<=Rule::Threshold&&scene==Stage::Sentry)shift();
        first=end;
    }
}
void Fight::down(Fighter& f)
{
    announce(Signal::Down,f,f.lastSource);
    f.finalPose=f.act;f.departHop=f.hop;f.dropFrom=(std::max)(0.f,f.at().z-map.level(f.at()));
    f.fall=0;f.dead=.000001f;f.velocity=f.travelled=f.external={};f.hold=f.pull=f.stun=f.lift=0;
    f.act={};f.hop=Jump::End;f.brain.cancel();f.root.pos=map.project(f.at());
    f.reflex=f.wolf()?Action::WolfCollapse:Action::HeroCollapse;
}
void Fight::result()
{
    for(auto& f:bodies)if(f.exists&&!f.live()&&f.dead==0)down(f);
    if(outcome()||scene==Stage::Study)return;
    if(scene==Stage::Sentry&&king().life<=Rule::Threshold)shift();
    bool slain=king().exists&&!king().live()&&king().giant;
    if(!hero().live()||slain)
    {
        stage(!hero().live()?(slain?Stage::Draw:Stage::Lost):Stage::Won);
        pause();
        for(auto& f:bodies)if(f.live()&&!f.traveler())
        {
            f.finalPose=f.act;
            stop(f);f.velocity=f.travelled=f.external={};f.wish={};
            if(slain&&f.echo()){f.life=0;down(f);}
        }
        hazards.clear();
        if(scene==Stage::Won)
        {
            auto& h=hero();
            finale.prepare(map,h.root,king().root,h.lift);
            h.finalPose=h.act;h.departHop=h.hop;h.act={};
            h.hold=h.stun=h.pull=0;h.hop=Jump::End;
            h.velocity=h.travelled=h.external=h.wish={};
            announce(Signal::Offer,h,King,LastWord::Wait);
        }
        return;
    }
    if(scene==Stage::Pack&&!living(Hounds,Guests))
    {
        stage(Stage::Silence);announce(Signal::Interlude,hero(),King,1.65f);
    }
    if(scene==Stage::Silence&&phase+.00001f>=1.65f)
    {
        V spot=map.project(Survey::Home);
        if(Gap(spot,hero().at())<4.8f||!routeClear(spot,hero().at()))
        {
            V line=Toward(Survey::Entry,Survey::Home);
            for(int i=0;i<34;++i)
            {
                V p=hero().at()+YawBy(line,(i%2?-1:1)*((i+1)/2)*.218f)*6.94f;
                if(routeClear(hero().at(),p)){spot=p;break;}
            }
        }
        stage(Stage::Sentry);
        deploy(King,Kind::Warden,spot,Toward(spot,hero().at()),Rule::SentrySize,Rule::Mortal);
        king().brain.rest=.36f;
        announce(Signal::Arrival,king(),Hero);
    }
}
}
