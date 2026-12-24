#pragma once
#include "Simulation/Fight.h"
#include "Motion/LabData.h"
#include "Motion/StrideDrive.h"
#include "Motion/Fall.h"
#include "Studio/DEPerformer.h"

namespace DEPlay
{
// Clip time belongs to the simulation. Foot phasing, breathing, soft transitions and cloth
// advance on the visual clock only. No root motion or animation notify spends player life.
struct FPlayerPose
{
    Demi::StrideDrive Feet;
    Demi::PadDrive::Snare Haul;
    Demi::LastStep FallPath;
    Demi::Root Last{},ReleasedRoot{};
    Demi::V Smoothed{};
    Demi::Mount Start{},Grasp{};
    int Stamp=-1,Gait=-1;
    float Protraction=0;
    bool Backing=false;
    int Trailing=-1;
    float OldPhase=0,MatchClock=0;
    Demi::V CrossStep{1,0,0};
    float TurnStep=0;
    uint32 PreviousTake=0;
    bool Discontinuity=true,InAir=false,StillJump=false,Left=false,Placed=false;
    float Speed=0,Phase=0,GripTime=0,Safe=0,Flight=-1,Head=0,Pitch=0;
    void Closing(const Demi::Fight& Battle,const Demi::LabData& Bank,UDELibrary* CastList,FDEPerformance& Pose);
    void FallenAxe(const Demi::Fight& Battle,const Demi::Fighter& F,FDEPerformance& Pose);
    void Uncrowned(const Demi::Fight& Battle,FDEPerformance& Pose);
    void Apply(const Demi::Fight& Fight,int Index,const Demi::LabData& Bank,UDELibrary* CastList,
               ADEPerformer* Actor,float Delta,const Demi::Expression* RecordedFace=nullptr);
};
}
