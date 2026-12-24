#pragma once
#include "Motion/Ledger.h"
#include <charconv>
namespace Demi
{
// These are observations. Neither the mixer, renderer nor a replay reader can award a hit.
enum class Signal:uint8_t
{
    Input,Buffered,Refused,Start,Lock,PassStart,Miss,Contact,Deflect,Recoil,Stop,Release,Abort,
    Stun,Damage,Shift,JumpOff,JumpLand,Down,Interlude,Arrival,Victory,SkillReturn,
    Cast,Armed,Burst,Dissolve,Cure,Pull,Stage,Reflection,Step,Bark,Audio,
    BodyLand,Offer,Execute,Latch,Sever,FinishLand,Count
};
inline constexpr const char* Signals[]={
    "input","buffer","reject","start","commit","pass","miss","touch","block","recoil","hold","release","cancel",
    "stun","damage","shift","takeoff","landing","fall","interlude","arrive","victory","ready",
    "cast","arm","burst","expire","heal","pull","stage","reflection","step","growl","audio",
    "body_land","offer","execute","latch","sever","finish_land"
};
static_assert(sizeof(Signals)/sizeof(*Signals)==int(Signal::Count));
struct Notice
{
    Signal what=Signal::Input;
    int from=0,to=-1;
    Action move=Action::Still;
    int number=0,pass=-1;
    V at{},normal{},velocity{};
    float amount=0,clock=0,since=0,scale=1;
    int tick=0,take=0,detail=0;
    // Transient presentation cue. Capture the pre-contact decision before
    // health is changed or the Warden replaces his bar. Not a damage flag.
    bool empoweredBlow=false;
    static constexpr const char* Header="tick,offset_s,event,source,target,move,take,pass,clip_s,amount,number,flags,scale,x,y,z,nx,ny,nz,vx,vy,vz\n";
    void append(std::string& line)const
    {
        char temp[48];
        auto integer=[&](int i){
            auto out=std::to_chars(temp,temp+sizeof temp,i);
            line.append(temp,out.ptr);line.push_back(',');
        };
        auto numberText=[&](float v){
            auto out=std::to_chars(temp,temp+sizeof temp,v,std::chars_format::fixed,7);
            line.append(temp,out.ptr);line.push_back(',');
        };
        auto vectorText=[&](V v){numberText(v.x);numberText(v.y);numberText(v.z);};
        integer(tick);numberText(since);
        line+=Signals[int(what)];line+=',';
        integer(from);integer(to);
        line+=Describe(move).key;line+=',';
        integer(take);integer(pass);
        numberText(clock);numberText(amount);integer(number);integer(detail);numberText(scale);
        vectorText(at);vectorText(normal);vectorText(velocity);line.back()='\n';
    }
};
struct Journal
{
    std::string data;
    int samples=0;
    void clear()
    {
        data=Notice::Header;
        data.reserve(16384);
        samples=0;
    }
    void record(const Notice& n)
    {
        if(!samples)clear();
        n.append(data);
        ++samples;
    }
};
}
