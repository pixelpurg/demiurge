#pragma once
#include "Motion/Anatomy.h"
#include "Motion/Control.h"
#include "Motion/Journal.h"
#include "Motion/Mortality.h"
#include "Motion/LastWord.h"

namespace Demi
{
// The authority uses metres, seconds and full-precision pose curves, independent of rendering.
// Slot numbers remain stable through a death. A generation changes each time a slot is re-used.
inline constexpr int Hero=0,King=1,Hounds=2,Guests=6,Actors=9;
inline constexpr float BeatTime=Pulse::Step;
inline float Gap(V a,V b){return (a-b).flat().len();}
inline V Toward(V from,V to,V fallback={1,0,0})
{
    V d=(to-from).flat();
    return d.sq()>.000001f?d.unit():fallback;
}
inline V Approach(V v,V goal,float maxStep)
{
    V diff=goal-v;
    return diff.sq()<=maxStep*maxStep?goal:v+diff.unit()*maxStep;
}
inline void Decay(float& timer,float dt){timer=(std::max)(timer-dt,0.f);}
inline bool Crossing(float before,float after,float marker)
{
    return (marker==0?before==0:before<marker)&&after>=marker&&after>before;
}
enum class Stage:uint8_t{Study,Pack,Silence,Sentry,Rising,Giant,Lost,Won,Draw};
enum class Kind:uint8_t{Traveler,Warden,Wolf,Echo};
enum class Risk:uint8_t{Bottle,Front,Fork,Fire,Iron=5,Hook};
enum HitFlag:int{Blocked=1,Critical=2,Glance=4,Flank=8,Solid=16,Ground=64,Closing=128,Grab=256,Charged=512,Interrupt=1024,Linked=2048};
struct Intent
{
    Action action=Action::Still;
    int id=0,aim=-1,stamp=-1;
    float clock=0,old=0,rate=1,grade=0;
    V origin{},heading{},goal{},pivot{};
    float reach=0;
    bool hit=false,locked=false,halted=false,swift=false,released=false;
    bool steering=false,automatic=false,cleanCross=false;
    unsigned hits[25]{};
    int first[Actors]{};
    float link(const Timing& t)const
    {
        if(!t.chain)return 0;
        return cleanCross?Rule::LinkCross:t.chain+(hit?0:t.missLag);
    }
    bool replaceable(const Timing& t)const
    {
        return automatic&&Basic(action)&&!hit&&clock<Rule::Priority&&clock<t.cue&&clock<t.open;
    }
    // Hold on the solved edge crossing, even if it fell between two 120 Hz samples.
    // The logical clock and hit mask never rewind. Ease out the sub-tick difference after release.
    float stopTime=-1,late=0;
    V offset{};
    float twist=0;
    void seat(const Travel& pass,float impact)
    {
        if(impact<pass.start-.00001f||impact>pass.end+.00001f)return;
        stopTime=pass.end;late=Clamp(pass.end-impact,0,pass.end-pass.start);
        Root touch=pass.at(pass.portion(impact));
        offset=touch.pos-pass.b.pos;twist=AngleDelta(pass.b.dir.yaw(),touch.dir.yaw());
    }
    float press(float t)const{return stopTime<0||t<stopTime-.00001f?0:1-Ease(0,.039f,t-stopTime);}
    float view(float t)const{return t-late*press(t);}
    Root viewRoot(Root at,float t)const
    {
        float amount=press(t);
        if(amount>0){at.pos+=offset*amount;at.dir=YawBy(at.dir,twist*amount);}
        return at;
    }
    bool busy()const{return action!=Action::Still;}
    float progress(const Ledger& book)const{return busy()?Sat(clock/book.time(action).length):0;}
    bool cross(float instant)const{return Crossing(old,clock,instant);}
};
struct Mind
{
    float rest=0,retreat=0,orbit=0,repath=0,breath=0,crowd=0;
    float range=4,wait=0,last=-100,bias=1;
    int step=0,manner=0,pattern=0,attacks=0;
    V destination{},waypoint{};
    std::vector<V> road;
    int post=0;
    void cancel(){road.clear();post=0;repath=0;}
};
struct Fighter
{
    Kind kind=Kind::Traveler;
    int id=0,stamp=0,life=0,maximum=1;
    bool exists=false,giant=false,wings=false;
    Root root{},prior{};
    V velocity{},wish{},external{},travelled{},pullTo{};
    Intent act{},finalPose{};
    float dropFrom=0,departHop=Jump::End;
    Mind brain{};
    BladeWake wake{};
    float lift=0,hop=Jump::End,hold=0,stun=0,immune=0,pull=0,grace=0;
    float age=0,dead=0,hurtAge=10,visible=1,fall=0,healAge=10;
    float recoil=0,exertion=0,turn=0,steps=0;
    int lastSource=-1,lastLoss=0;
    Action struckBy=Action::Still; // Latched at contact so a cancel cannot change the reaction.
    V impulse{},wound{};
    GroundFall descent{};
    Action reflex=Action::Still;
    bool live()const{return exists&&life>0;}
    bool traveler()const{return id==Hero;}
    bool wolf()const{return kind==Kind::Wolf;}
    bool echo()const{return kind==Kind::Echo;}
    bool primary()const{return id==King;}
    bool busy()const{return act.busy();}
    bool busy(Action a)const{return act.action==a;}
    bool storm()const{return busy(Action::HeroBladestorm);}
    bool blocking()const{return busy(Action::HeroBrace);}
    bool jumping()const{return hop<Jump::Land;}
    bool braced()const{return busy(Action::HartUnseal)||busy(Action::HartEchoCall);}
    bool away()const{return lift>.075f&&!wolf();}
    bool canThink()const{return live()&&!busy()&&stun<=0&&hold<=0&&pull<=0;}
    bool anchored()const{return giant||braced();}
    Separation space()const{return giant?HartGap:wolf()?WolfGap:echo()?EchoGap:GuardGap;}
    V at()const{return root.pos;}
    V dir()const{return root.dir;}
    Travel motion()const{return {prior,root,act.action,act.old,act.clock,act.grade,wolf(),giant};}
};
struct Hazard
{
    Risk kind=Risk::Bottle;
    Action action=Action::Still;
    int id=0,source=King,cast=0,count=0;
    V origin{},heading{},target{},at{},was{};
    float age=0,arm=0,end=0,width=0,speed=0,next=0;
    bool touched=false;
    bool warning()const{return age<arm;}
    bool shot()const{return kind==Risk::Iron||kind==Risk::Hook;}
    bool line()const{return kind==Risk::Front||kind==Risk::Fork||kind==Risk::Fire;}
    bool armed()const{return age>=arm&&age<end&&!touched;}
    float progress()const{return Sat(age/(arm+.000001f));}
};
struct PackPlan
{
    float lead=-1,next=1.11f,howl=1.56f;
    int initiator=Hounds,previous=-1;
    bool open(float clock)const{return lead>=0&&clock>=lead+2;}
};
struct Rite
{
    float clock=0,next=1.9f,breath=0,charge=12.67f,stomp=4.5f,turn=1;
    float retreat=0,hold=0;
    float low=1.6f,sweep=4.4f,form=1.5f,front=0;
    V sites[3]{};
    int packs=0,phrase=0,specials=0,attempts=0;
    bool diving=false,awaiting=false,secondWave=false,returning=false;
    V ray{};
};
struct PendingHit
{
    float when=0;
    int from=0,to=0,id=0,pass=0,flags=0,loss=0;
    Action move=Action::Still;
    Contact event{};
    int sourceGeneration=0,targetGeneration=0;
};
// Single-simulation ownership. Call feed on every render frame including edges between two steps.
// Each fixed step emits ordered immutable observations. Consume them after any number of steps.
// The rewindable part of a round. Excludes pathfinding scratch space, static tables,
// world references, the transient contact queue and notices already delivered to the view.
struct RoundState
{
protected:
    unsigned randomState=1;
    int serial=0,wave=0,incarnation=0;
    float stepClock=0;
public:
    unsigned seed=0;
    int tick=0;
    float clock=0,phase=0,fever=0,groundMark=0,denial=0;
    Stage scene=Stage::Study;
    PackPlan pack{};
    Rite rites{};
    LastWord finale{};
    Buffer commands{};
    FrameInput keys{};
    Fighter bodies[Actors]{};
    std::vector<Hazard> hazards;
    V marker{},markDir{};
    bool cursorOrder=false;
};
class Fight:public RoundState
{
    Paths navigator;
    std::vector<PendingHit> impacts;
    float random(float low=0,float high=1);
    void stage(Stage s);
    void deploy(int id,Kind kind,V p,V face,float size,int hp);
    void enterPack();
    void actorTimers(Fighter& f);
    void lastWord();
    void advance(Fighter& f);
    void resolveSpace();
    void finish(Fighter& f);
    void start(Fighter& f,Action a,int target,V aim,V destination);
    void stop(Fighter& f,bool cancel=false);
    void walkTo(Fighter& f,V position,float speed,float exclusion=0);
    void makeRoute(Fighter& f,V target,Circle avoid={});
    void input();
    void playerMove();
    void stepPlayer(Fighter& f);
    void press(const Press& key);
    void ask(Skill slot,Pointing aim,bool automatic);
    Denied commit(Request& cast);
    void jump();
    void missile(Fighter& f);
    void stalk();
    void thinkGuard(Fighter& f);
    void march(Fighter& f);
    void shift();
    void ritual();
    bool special(Action a);
    void cast(Fighter& f);
    bool arrange();
    void summon();
    void addFront(bool second);
    void hazardStep();
    void collide();
    void settle();
    void deliver(const PendingHit& hit);
    void flinch(Fighter& f,int source,V at,V impulse,int hp,float power,Action move);
    void stumble(Fighter& f,float stun);
    void down(Fighter& f);
    void result();
    void queue(int source,int target,Action a,int cast,int pass,Contact event,float fraction,int value=0,int flags=0);
    void hurtHero(Action a,int value,V at,V normal,int number,int flags=Ground,float fraction=1);
public:
    const Library& edges;
    const Survey& map;
    Ledger book;
    bool valid=false;
    std::vector<Notice> events;
    void restore(const RoundState& saved)
    {
        static_cast<RoundState&>(*this)=saved;
        impacts.clear();events.clear();
    }
    explicit Fight(const Library& library,const Survey& land):edges(library),map(land)
    {
        valid=book.bind(library)&&land.side>0;
        events.reserve(256);hazards.reserve(32);impacts.reserve(64);
    }
    Fight(const Fight&)=delete;
    Fight& operator=(const Fight&)=delete;
    Fighter& hero(){return bodies[Hero];}
    Fighter& king(){return bodies[King];}
    const Fighter& hero()const{return bodies[Hero];}
    const Fighter& king()const{return bodies[King];}
    bool outcome()const{return scene==Stage::Lost||scene==Stage::Won||scene==Stage::Draw;}
    bool freeRoam()const{return scene==Stage::Study||scene==Stage::Won;}
    bool engaged()const{return !freeRoam()&&!outcome();}
    float radius()const{return freeRoam()?30.f:Survey::Radius;}
    bool targetable(int id)const{return id>0&&id<Actors&&bodies[id].live()&&!bodies[id].busy(Action::HartUnseal);}
    bool sighted(int id)const{return targetable(id)&&routeClear(hero().at(),bodies[id].at());}
    float entryRange(int id)const
    {
        const auto& f=bodies[id];
        return f.giant?3.28f:f.wolf()?2.19f:2.42f;
    }
    float gap(int id)const{return Gap(hero().at(),bodies[id].at());}
    int living(int first,int last)const;
    int closest(float distance=50,bool visible=true)const;
    Denied landing(V point)const;
    bool interruptible(const Fighter& f)const;
    bool routeClear(V a,V b)const{return map.clear(a,b,radius());}
    int underRay(V eye,V dir)const;
    V predicted(const Fighter& f,float duration)const;
    void note(Notice n);
    void announce(Signal what,const Fighter& f,int target=-1,float value=0,int number=0,int pass=-1);
    void begin(unsigned choice=91217,bool challenge=true);
    void feed(const FrameInput& next);
    void step();
    void pause();
    void clearEvents(){events.clear();}
    // Used by the same headless test library in the CLI and Unreal automation tests.
    friend class EncounterCheck;
};
}
