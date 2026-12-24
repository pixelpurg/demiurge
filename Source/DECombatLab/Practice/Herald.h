#pragma once
#include "Practice/DEPracticeMode.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "CanvasItem.h"

namespace DEPanel
{
using DEPlay::FPane;
using DEPlay::FDesk;
using DEPlay::FLayout;
using namespace Demi;
using Ink=FLinearColor;

enum class Trim:uint8
{
#define DE_PLATE(NAME,A,B,C,D) NAME,
#include "Studio/Plates.inl"
#undef DE_PLATE
};
inline constexpr FPane Ornaments[]=
{
#define DE_PLATE(NAME,A,B,C,D) {A,B,C,D},
#include "Studio/Plates.inl"
#undef DE_PLATE
};
inline const Ink White=Ink(1,1,1,1),Gold=Ink(1,.708f,.286f),Parchment=Ink(1,.905f,.698f),Sun=Ink(1,.837f,.48f);
inline const Ink Blue=Ink(.361f,.843f,.809f),Clay=Ink(.551f,.447f,.294f),Silver=Ink(.691f,.737f,.744f);
inline const Ink Black=Ink(.004f,.006f,.009f),Midnight=Ink(.0079f,.0147f,.0184f),Danger=Ink(1,.359f,.209f);
inline Ink Fade(Ink Base,float Alpha){Base.A*=Demi::Sat(Alpha);return Base;}
inline FPane At(float X,float Y,float W,float H){return {X-W*.5f,Y-H*.5f,W,H};}
inline FString Digits(int I){return FString::FromInt(I);}
inline FString Time(float Seconds){return Seconds>=1?Digits(FMath::CeilToInt(Seconds)):FString::Printf(TEXT("%.1f"),FMath::Max(0.f,Seconds));}
struct FHerald
{
    ADEPracticeMode& M;
    ADEFieldHUD& HUD;
    UCanvas& Page;
    const Fight& B;
    const FDesk& D;
    const FLayout& L;
    const Fighter& H;
    const Fighter& K;
    FHerald(ADEPracticeMode& Field,ADEFieldHUD& Overlay,UCanvas& Canvas):
        M(Field),HUD(Overlay),Page(Canvas),B(*M.Battle),D(M.Desk),L(D.Layout),H(B.hero()),K(B.king()){}
    void Surface();
    void Color(FPane R,Ink Tone);
    void Frame(FPane R,Ink Body=Midnight,float Weight=1.f);
    void Stamp(UTexture2D* Image,FPane R,Ink Tint=White,FPane UV={0,0,1,1},float Degrees=0);
    void Plate(Trim What,FPane R,Ink Tint=White,float Degrees=0);
    void Words(const FString& Text,float X,float Y,float Size,Ink Tint=Parchment,bool Title=false,bool Center=true,float Max=0);
    void Copy(FString Text,FPane Rect,float Height,Ink Tint=Silver);
    void Arc(UTexture2D* Image,FPane R,FPane UV,float Percentage=1.f,Ink Tone=White);
    void Middle(FString Text,float Y,float Size,Ink Tint=Gold,float Width=0,bool Title=true)
    {Words(Text,L.CX,Y,Size,Tint,Title,true,Width);}
    void Button(FPane R,FString Title,bool On=false);
    void Enemies();
    void Travel();
    void Ribbon();
    void Status();
    void Settings();
    void Compass(bool Full);
    void End();
    void Lesson();
    void Tooltip(Skill Which);
};
}
