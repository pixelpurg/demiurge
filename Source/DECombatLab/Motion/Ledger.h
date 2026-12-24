#pragma once
#include "Motion/EdgeTracks.h"
#include "Motion/TakeCatalog.h"
namespace Demi
{
enum class Action : uint8_t
{
    Still,
#define DE_MOTION(KEY,SLOT,NAME,MODE,POWER) KEY,
#include "Motion/Actions.inl"
#undef DE_MOTION
    Count
};
enum class Skill : int8_t
{
    None,
#define DE_SKILL(A,B,C,D,E) A,
#include "Motion/Settings.inl"
#undef DE_SKILL
    Count
};
enum class Method : uint8_t
{
    None,Buff,Contact,Crest,Dive,Fist,Flask,Foot,Front,Heal,Hold,Landing,Lane,Missile,Rays,Reaction,Return,Rise,Shoulder,Summon
};
struct SkillCard
{
    Action action;
    const char* key;
    const char* title;
    const char* icon;
    const char* detail;
};
struct Direction
{
    const char* key;
    Skill skill;
    const char* title;
    Method method;
    int power;
};
inline constexpr SkillCard Cards[]={
    {Action::Still,"","","",""},
#define DE_SKILL(A,B,C,D,E) {Action::Hero##A,#B,C,D,E},
#include "Motion/Settings.inl"
#undef DE_SKILL
};
inline constexpr Direction Directions[]={
    {"",Skill::None,"",Method::None,0},
#define DE_MOTION(KEY,SLOT,NAME,MODE,POWER) {#KEY,Skill(SLOT),NAME,Method::MODE,POWER},
#include "Motion/Actions.inl"
#undef DE_MOTION
};
static_assert(int(Action::Count)==50&&int(Skill::Count)==14);
inline const Direction& Describe(Action a){return Directions[int(a)];}
inline Skill Slot(Action a){return Describe(a).skill;}
inline Method How(Action a){return Describe(a).method;}
inline const SkillCard& Card(Skill k){return Cards[int(k)];}
inline bool Basic(Action a){return a==Action::HeroCut||a==Action::HeroReturn;}
inline bool Cleave(Action a){return Basic(a)||a==Action::HeroCrosscut||a==Action::HeroReapingCircle||a==Action::HeroExecutioner;}
inline bool Hurt(Action a){return How(a)==Method::Reaction;}
inline bool Fallen(Action a){return a==Action::HeroCollapse||a==Action::HeroYield||a==Action::WolfCollapse;}
inline bool Projectile(Action a){return How(a)==Method::Missile;}
inline bool Ordinary(Action a){return How(a)==Method::Contact;}
inline bool Lunging(Action a){return a==Action::HartRakingDash||a==Action::HartThornWheel;}
inline int StrikePower(Action a,int health,int maximum)
{
    const auto& row=Describe(a);
    if(a==Action::HeroExecutioner&&health*10<maximum*3)return (row.power*8+2)/5;
    return row.power;
}
class Ledger
{
    const Track* moves[int(Action::Count)]{};
    const Take* clips[int(Action::Count)]{};
public:
    bool bind(const Library& source)
    {
        for(int i=1;i<int(Action::Count);++i)
        {
            const char* key=Directions[i].key;
            moves[i]=source.find(key);
            if(!moves[i])return false;
            for(const auto& entry:Catalog)if(std::strcmp(entry.action,key)==0){clips[i]=&entry;break;}
            if(!clips[i]||std::abs(clips[i]->seconds-moves[i]->time.length)>.0002f)return false;
        }
        return true;
    }
    const Take* take(Action a)const{return clips[int(a)];}
    const Track* get(Action a)const{return moves[int(a)];}
    const Track& operator[](Action a)const{return *get(a);}
    const Track& operator[](Skill k)const{return *get(Card(k).action);}
    const Timing& time(Action a)const{return (*this)[a].time;}
    float cooldown(Skill k)const{return (*this)[k].time.cooldown;}
};
}
