#pragma once
#include "Simulation/Rehearsal.h"
#include "CoreMinimal.h"
#include "Motion/PawSole.h"

class ADEPracticeMode;
namespace DEPlay
{
struct FTrial
{
#if WITH_EDITOR
    TSharedPtr<class FViewportStream> Recorder;
#endif
    int32 Pace=0,Frame=0,Lead=0,Written=0,Tail=0,Mode=2,Measure=0;
    int32 Seed=91218,EndAt=0,First=0,Stride=0,LastShot=0,MenuFrame=-1;
    bool KeyProbe=false,ShowExchange=false,Welcome=false;
    int32 ExchangeFrame=-1;
    float TestX=.5f,TestY=.5f;
    float FinishAt=-1;
    bool LiveClock=false,Kinematic=false,Complete=false,Success=false,Ready=false,ShowMenu=false;
    double Checkpoint=0,Started=0;
    FString Folder,Queued,Output,Markers,Tracks,Boots,EndingPose;
    bool MeasureContact=false,MeasurePads=false,Bound=false;
    DEGround::FPawSole Soles[4];
    int32 TipId[4]{},MidId[4]{};
    FString Pads;
#if WITH_EDITOR
    FString Fitting;
    bool Tailor=false,ArmReport=false;
#endif
    int32 Drawn=-1,Reads=0;
    float FacialError=0,Peak=0;
    Demi::Rehearsal Pilot;
    Demi::Journal Record;
    TArray<int32> Times;
    TArray<float> Timing;
    bool Active()const{return Pace>0;}
    bool Parse();
    int Steps(const Demi::Fight& Battle);
    void Review(ADEPracticeMode& ModeActor);
    void Inspect(ADEPracticeMode& ModeActor);
};
}
