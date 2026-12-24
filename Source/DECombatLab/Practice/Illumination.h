#pragma once
#include "Motion/Tread.h"
#include "Practice/Effects.h"
namespace DEPlay
{
using namespace Demi;
using DEPaint::Tint;
using DEPaint::Alpha;
using DEPaint::MixColor;
inline const Tint Gold(1,.532f,.076f),Honey(1,.306f,.028f),Wheat(1,.843f,.456f),Ice(.088f,.615f,1),
    Plum(.563f,.117f,1),Flint(.061f,.037f,.025f),Ember(1,.102f,.009f),Orchid(1,.043f,.29f),
    Moon(.541f,.823f,1),Marine(.08f,1,.852f),Frost(.214f,.287f,1),Ash(.062f,.041f,.034f);
struct FLightshow
{
    const Fight& B;
    ADELightPaint& P;
    FLanterns& Lights;
    const Fighter& H;
    const Fighter& K;
    const Survey& Land;
    const Intent& Cast;
    float Now=0;
    int Quality=1;
    FLightshow(const Fight& Battle,ADELightPaint& Brush,FLanterns& Projector,int Profile):
        B(Battle),P(Brush),Lights(Projector),H(B.hero()),K(B.king()),Land(B.map),Cast(K.act),Now(B.clock),Quality(Profile){}
    static float Random(int Key,int Lane=0){return Rule::Die(uint32(Key)*3917u+uint32(Lane)*39u);}
    V Ground(V At,float Raise=.06f)const{return Land.project(At)+Up*Raise;}
    float Fade(V At)const{return 1-Ease(15,27,Gap(At,H.at()));}
    void Glisten(V Origin,float Radius,float Bright,Tint Tone);
    void Halo(V Center,float Radius,float Thickness,Tint Shade,float Begin=0,float Finish=Tau,int N=48);
    void Mark(V Center,float Radius,float Amount,Tint Tone,bool Warning=true);
    void Road(V A,V To,float Thickness,Tint Color);
    void Hail(V Point,V Axis,float Time,int Count,int Key,float Force,Tint Tone);
    void Spray(V Point,float Time,float Delay,int Seed,Tint Tone);
    void SteelCharge();
    void Verdict(const FResidue& Event,V Contact,V Velocity,V Side);
    void Flourish(const Fighter& F);
    void UnderMantle();
    void OathGuard(const FResidue& Event,V At,V Toward);
    void WeaponCue(const Fighter& F);
    void Techniques();
    void Sunlance();
    void DriveOff(const FResidue& E);
    void ShoulderBreak(const FResidue& E,V At,V Aim);
    void RushWind(const Fighter& F,float Speed,bool Horns);
    void ForgedContact(const FResidue& E,V At,V Along,V Across);
    void EarthBreak(V At,float Age,float Size,int Seed,Tint Color,float Strength);
    void EarthCurrent(V At,V Heading,float Age,int Seed);
    void Rebound(const FResidue& E);
    void Calling(const Fighter& F);
    void ArcFlash(V At,V End,int Seed,float Intensity,float Width);
    void ForkedGround(const Hazard& Z,float Weight);
    void CinderCurl(const Hazard& Z,float Weight);
    void Shear(const FResidue& Event,V Origin,V Motion,V Across);
    void Rupture(const FResidue& Event);
    void FaultMark(V Center,float Clock);
    void Downdraft(const Fighter& F);
    void ContactLight(const FResidue& Event);
    void Wake(const FResidue& Event);
    void Breath(const Fighter& Fighter);
    void Projectile(const Hazard& Z);
    void ReadyRelic();
    void Reel(const Fighter& F);
    void Flask(V At,V Forward,float Turn,float Heat);
    void Firepatch(const Hazard& Z);
    void Wave(const Hazard& Z);
    void Thunder(V A,V To,float Width,int Key,float Weight);
    void Score(const Fighter& Enemy);
    enum class EForewarning:uint8 {Charge,Rift,Judgement};
    void WarningLane(V Start,V End,float Radius,float Fill,EForewarning Sign);
    void Charge(V Start,V End,float Radius,float Age);
    void Sentence();
    void Field(Pointing Pointer);
    void Coronation();
    void OnGround(const Fighter& F);
    void WolfBurst(const Fighter& F);
    void SeverSpray(float Age,float Released);
    void LastChain(V Wrist,V Horn);
    void ClosingBlow();
    void BloodFan(V Point,V Direction,float Age,int Seed,float Size,bool Sever);
    void Spatter(V Point,V Direction,float Size,float FadeOut,int Seed);
    void Breeze();
};
}
