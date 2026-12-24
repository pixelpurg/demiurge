#pragma once
#include "Studio/DELightPaint.h"
#include "Simulation/Fight.h"

class UPointLightComponent;
namespace DEPlay
{
struct FFlash
{
    Demi::V At{};
    FLinearColor Tone{};
    float Lux=0,Radius=0,Value=0;
};
struct FResidue
{
    Demi::Notice Info{};
    float Born=0,Life=1;
    int Hash=0;
    Demi::V Socket{};
};
struct FEarthmark
{
    Demi::V At{};
    float Born=0,Life=0,Yaw=0,Span=0,Depth=0;
    bool Soot=false;
};
struct FLanterns
{
    static constexpr int Limit=5;
    UPointLightComponent* Lamps[Limit]{};
    FFlash Best[Limit]{};
    void Attach(ADELightPaint* Support);
    void Offer(Demi::V At,FLinearColor Tint,float Power,float Radius,float Score);
    void Apply();
};
struct FEffects
{
    TArray<FResidue> After;
    TArray<FEarthmark> Earth;
    FLanterns Lights;
    Demi::V HookHand{},Antler{};
    int Faces=0;
    void Reset(){After.Reset();Earth.Reset();}
    void Receive(const Demi::Fight& Fight,const Demi::Notice& N);
    void Draw(const Demi::Fight& Fight,ADELightPaint& Paint,Demi::Pointing Mouse,int Profile);
};
}
