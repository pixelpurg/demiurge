#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Motion/Control.h"
namespace DEPlay
{
struct FPane
{
    float X=0,Y=0,W=0,H=0;
    bool Has(float U,float V)const{return U>=X&&V>=Y&&U<X+W&&V<Y+H;}
    float CX()const{return X+.5f*W;}
    float CY()const{return Y+.5f*H;}
    FPane In(float D)const{return {X+D,Y+D,W-2*D,H-2*D};}
};
// Both input and painting work in the same centred design units at every aspect.
struct FLayout
{
    static constexpr int Slots=Demi::Buffer::Count;
    float S=1,W=1920,H=1080,X=-1,Y=-1,CX=960,CY=540;
    FPane SlotsArea,Slot[Slots],Menu,Map,ZoomIn,ZoomOut;
    FPane Rows[Slots],Quality[3],Actions[6],Music,Sounds,LeftMode,Impulse,Close,Lower;
    FPane Atlas,AtlasLeave;
    FPane Finisher()const{return {CX-189,H-243,378,79};}
    bool Over(FPane R)const{return R.Has(X,Y);}
    int Hit(const FPane* Rects,int N,int First=0)const
    {
        for(int I=First;I<N;I++)if(Over(Rects[I]))return I;
        return -1;
    }
    void Measure(int32 Width,int32 Height,float MouseX,float MouseY);
};
struct FDesk
{
    using Skill=Demi::Skill;
    static constexpr int Count=Demi::Buffer::Count;
    FLayout Layout;
    FKey Bindings[Count];
    FString Names[Count],Message;
    Skill MouseSlot=Skill::None,Rebind=Skill::None,Hover=Skill::None;
    int32 Quality=1,Wheel=-1,MapZoom=1,Last=-1;
    bool Menu=false,Atlas=false,Music=true,Sound=true,EnemyOrder=false,Focused=true;
    bool DisplayStats=false,Captured=false,MoveOnly=false,Shake=true,GroundOrder=false;
    float Delay=0,Toast=0;
    bool Testing=false;
    FString File()const;
    void Reset();
    void Refresh();
    void Read();
    void Write()const;
    bool Assign(Skill Where,FKey Key);
    bool Busy()const{return Menu||Atlas;}
    Skill Match(FKey Key)const;
    void Point(float Delta);
    bool Over()const;
    void Tip(FString Text){Message=MoveTemp(Text);Toast=2.2f;}
};
}
