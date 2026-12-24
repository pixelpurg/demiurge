#pragma once
#include "Motion/Ledger.h"
namespace Demi
{
namespace Rule
{
constexpr int Life=300,Plate=25,Heal=105,Mortal=478,Threshold=47,Second=3824,Armor=36;
constexpr int PackOne=Second*70/100,PackTwo=Second*35/100,Echo=65,Canine=215;
constexpr float SentrySize=1.12f,KingSize=3.36f,HeroSpeed=5.4f,Walk=1.44f;
constexpr float Threat=1.59f,Crown=1.94f,Minion=1.42f,Tusk=1.29f;
constexpr float Hurry=1.2f,Giant=1.3f,BonusLeft=7,Delay=.248f;
constexpr float StormCommit=2.f;
constexpr float Steering=HeroSpeed,ThroughCut=HeroSpeed*.90f,LinkCross=.619f,Priority=.095f,HoldMargin=.11f;
constexpr float CutStun=1.5f,HammerStun=5.f,Immunity=1.f;
constexpr float Nova=2,SafeReach=.64f,CastRadius=16,Drive=10,Hook=12,Hammer=8;
constexpr int Burn=10,Direct=50,Steam=60,Thunder=90,Fork=30,Violet=220,Landing=104,Trample=32,Charge=44;
constexpr float Oil=1.8f,Span=12,MainLine=2.6f,ForkLine=1.95f,Ankle=.24f,Heel=2.78f;
constexpr float Lift=.406f,Stay=1.667f,Drop=2.59f,Altitude=4.16f,Crater=2.18f;
constexpr float Spring=.255f,Plant=1.055f,Strike=1.73f,Align=1.08f,RetreatRise=1.67f;
constexpr float RunAt=.84f,RunOff=1.99f,Lane=14.4f,Girth=1.29f;
constexpr float RushAt=.568f,RushOff=1.246f,RushSpan=6.28f,Twist=.56f,Twice=2.22f,TwirlSpan=4.76f;
constexpr float Caution=1.6f,Circuit=6.f;
inline int Integer(float x)
{
    // Mathf.RoundToInt uses the even integer on a tie.
    const int i=int(x);
    const float f=x-float(i);
    return i+(f>.5f||(f==.5f&&(i&1))?1:0);
}
inline int After(int raw,int armor,float weight=1)
{
    if(raw<=0)return 0;
    return (std::max)(1,Integer(float(raw)*weight*(100.f/(100+armor))));
}
inline int AgainstPlate(const Track& motion,bool echo,bool brace,bool storm)
{
    const float factor=echo?1.f:motion.shape==Shape::Jaw?.35f*.60f:.60f;
    int loss=After(echo?9:int(motion.time.damage),Plate,factor*(storm?.75f:1.f));
    return !brace||!loss?loss:(std::max)(1,Integer(.4f*loss));
}
inline int Hazard(int cost,bool storm){return storm?Integer(cost*.75f):cost;}
inline unsigned Draw(unsigned n)
{
    n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16);
}
inline float Die(unsigned seed){return float(Draw(seed)>>8)*(1.f/16777216.f);}
struct Roll{int total=0;bool critical=false;};
inline Roll Attack(Action move,int health,int maximum,bool giant,bool fever,unsigned seed,int serial,int pass,int target)
{
    const int amount=StrikePower(move,health,maximum);
    if(!amount)return {};
    const unsigned card=Draw(seed)^Draw(unsigned(serial)*257+unsigned(pass));
    const bool critical=Die(card^Draw(unsigned(target-1)))<(fever?.15f:.05f);
    int raw=Integer(amount*(fever?1.25f:1.f)*(critical?1.5f:1.f));
    return {After(raw,giant?Armor:0),critical};
}
inline float ChargeCurve(float x,float edge)
{
    if(x<=0||x>=1)return Sat(x);
    if(x<edge)return .5f*x*x/(edge*(1-edge));
    if(x>1-edge)return 1-.5f*(1-x)*(1-x)/(edge*(1-edge));
    return (x-edge*.5f)/(1-edge);
}
inline float Flight(float t)
{
    if(t<=Lift||t>=Drop)return 0;
    if(t<1.092f)
    {
        const float u=1-Ramp(Lift,1.092f,t);
        return Altitude*(1-u*u);
    }
    if(t<1.914f)
    {
        const float depth=std::sin(Pi*Ramp(1.092f,1.914f,t));
        return Altitude-.27f*depth*depth;
    }
    const float q=Ramp(1.914f,Drop,t);
    return Altitude*(1-q*q*(.43f+.57f*q));
}
inline float Arch(float u,float top){return 4*top*u*(1-u);}
inline float Elapse(const Track& t,float from,float dt,bool swift)
{
    float ready=(std::min)(dt,(std::max)(0.f,t.time.shut-from));
    return ready+(dt-ready)*(swift?4.f/3.f:1.f);
}
}
}
