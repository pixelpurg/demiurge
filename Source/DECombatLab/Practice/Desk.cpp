#include "Practice/Desk.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"

namespace DEPlay
{
static constexpr int Order[]={1,5,6,7,2,12,13,3,4,8,9,10,11};
static constexpr const TCHAR* Preferences=TEXT("ElderGate.Player");
void FLayout::Measure(int32 Width,int32 Height,float MouseX,float MouseY)
{
    S=FMath::Max(.125f,FMath::Min(Width/1520.f,Height/1080.f));
    W=Width/S;H=Height/S;CX=W*.5f;CY=H*.5f;
    X=MouseX/S;Y=MouseY/S;
    const float Left=CX-528;
    float At=Left;
    for(int I=0;I<Slots-1;I++)
    {
        if(I==4||I==7||I==9||I==11)At+=18;
        Slot[Order[I]]={At,H-105,72,83};
        At+=76;
    }
    SlotsArea={Left-14,H-119,At-Left+24,119};
    Lower={CX-233,H-156,466,42};
    Map={W-239,30,200,200};
    ZoomIn={Map.X+181,Map.Y+41,32,32};
    ZoomOut={Map.X+190,Map.Y+84,32,32};
    Menu={CX-527,CY-426,1054,852};
    for(int I=0;I<Slots-1;I++)Rows[Order[I]]={Menu.X+43,Menu.Y+164+I*46.f,455,42};
    for(int I=0;I<3;I++)Quality[I]={CX+45+I*147,Menu.Y+169,141,53};
    Music={CX+45,Menu.Y+312,214,46};Sounds={CX+268,Menu.Y+312,214,46};
    LeftMode={CX+45,Menu.Y+407,214,46};Impulse={CX+268,Menu.Y+407,214,46};
    for(int I=0;I<6;I++)Actions[I]={CX+45+223*(I%2),Menu.Y+584+63*(I/2),214,52};
    Close={Menu.X+Menu.W-73,Menu.Y+26,46,46};
    Atlas={CX-400,CY-391,800,800};
    AtlasLeave={Atlas.X+819,Atlas.Y-50,43,43};
}
static FKey DefaultKey(int I)
{
    const FString Id=UTF8_TO_TCHAR(Demi::Card(Demi::Skill(I)).key);
    if(Id==TEXT("1"))return EKeys::One;
    if(Id==TEXT("2"))return EKeys::Two;
    if(Id==TEXT("3"))return EKeys::Three;
    if(Id==TEXT("4"))return EKeys::Four;
    return FKey(FName(*Id));
}
static bool Available(FKey Key)
{
    if(!Key.IsValid()||Key==EKeys::W||Key==EKeys::A||Key==EKeys::S||Key==EKeys::D||Key==EKeys::M||Key==EKeys::R)return false;
    FString Name=Key.ToString();
    if(Name.Len()==1&&FChar::IsAlpha(Name[0]))return true;
    const FKey Extra[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,
        EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,
        EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine,EKeys::ThumbMouseButton,EKeys::ThumbMouseButton2};
    for(auto& K:Extra)if(Key==K)return true;
    return false;
}
FString FDesk::File()const{return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(Testing?TEXT("Review/Bindings.ini"):TEXT("ElderGate.ini")));}
void FDesk::Reset()
{
    for(int I=1;I<Count;I++)Bindings[I]=DefaultKey(I);
    Refresh();
}
void FDesk::Refresh()
{
    for(int I=1;I<Count;I++)
    {
        const auto Key=Bindings[I];
        Names[I]=Key.GetDisplayName(false).ToString();
        if(Key==EKeys::ThumbMouseButton)Names[I]=TEXT("M4");
        if(Key==EKeys::ThumbMouseButton2)Names[I]=TEXT("M5");
        if(Key.ToString().StartsWith(TEXT("NumPad")))Names[I]=TEXT("N")+Names[I].Right(1);
    }
}
void FDesk::Read()
{
    Reset();
    FConfigFile Config;
    Config.Read(File());
    Config.GetInt(Preferences,TEXT("Quality"),Quality);Quality=FMath::Clamp(Quality,0,2);
    Config.GetInt(Preferences,TEXT("Lens"),Wheel);Wheel=FMath::Clamp(Wheel,-1,1);
    Config.GetInt(Preferences,TEXT("Scale"),MapZoom);MapZoom=FMath::Clamp(MapZoom,0,2);
    Config.GetBool(Preferences,TEXT("Music"),Music);Config.GetBool(Preferences,TEXT("Sound"),Sound);
    Config.GetBool(Preferences,TEXT("Timing"),DisplayStats);
    Config.GetBool(Preferences,TEXT("MoveOnly"),MoveOnly);
    Config.GetBool(Preferences,TEXT("Shake"),Shake);
    for(int I=1;I<Count;I++)
    {
        FString Found;
        if(Config.GetString(Preferences,UTF8_TO_TCHAR(Demi::Card(Skill(I)).icon),Found))
        {
            FKey Key{FName(*Found)};
            if(Available(Key))Bindings[I]=Key;
        }
    }
    for(int I=1;I<Count;I++)if(Match(Bindings[I])!=Skill(I)){Reset();break;}
    Refresh();
}
void FDesk::Write()const
{
    FConfigFile Config;
    Config.SetInt64(Preferences,TEXT("Quality"),Quality);Config.SetInt64(Preferences,TEXT("Lens"),Wheel);
    Config.SetInt64(Preferences,TEXT("Scale"),MapZoom);
    Config.SetBool(Preferences,TEXT("Music"),Music);Config.SetBool(Preferences,TEXT("Sound"),Sound);
    Config.SetBool(Preferences,TEXT("Timing"),DisplayStats);
    Config.SetBool(Preferences,TEXT("MoveOnly"),MoveOnly);
    Config.SetBool(Preferences,TEXT("Shake"),Shake);
    for(int I=1;I<Count;I++)Config.SetString(Preferences,UTF8_TO_TCHAR(Demi::Card(Skill(I)).icon),*Bindings[I].ToString());
    Config.Write(File());
}
Demi::Skill FDesk::Match(FKey Key)const
{
    for(int I=1;I<Count;I++)if(Bindings[I]==Key)return Skill(I);
    return Skill::None;
}
bool FDesk::Assign(Skill Where,FKey Key)
{
    if(Where==Skill::None)return false;
    if(Key==EKeys::BackSpace)Key=DefaultKey(int(Where));
    if(!Available(Key)){Tip(TEXT("Choose a free letter, number or mouse side button."));return false;}
    Skill Other=Match(Key);
    if(Other!=Skill::None)Bindings[int(Other)]=Bindings[int(Where)];
    Bindings[int(Where)]=Key;
    Refresh();Rebind=Skill::None;Toast=0;return true;
}
bool FDesk::Over()const
{
    return Busy()||Layout.Over(Layout.SlotsArea)||Layout.Over(Layout.Lower)||Layout.Over(Layout.Map)||Layout.Over(Layout.ZoomIn)||Layout.Over(Layout.ZoomOut);
}
void FDesk::Point(float Delta)
{
    const int32 I=Busy()?-1:Layout.Hit(Layout.Slot,Count,1);
    Hover=I>0?Skill(I):Skill::None;
    Delay=(I==Last)?Delay+Delta:0;Last=I;
    Toast=FMath::Max(0.f,Toast-Delta);
}
}
