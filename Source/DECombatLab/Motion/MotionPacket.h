#pragma once
#include "CoreMinimal.h"
#include "Motion/EdgeTracks.h"
#include "Motion/PackStride.h"
#include "Motion/Expression.h"

class UAnimSequence;
enum class EDEArticulation : uint8 { Full,Upper,Lower,Arms,Face,Shoulders };
struct FDELayer
{
    UAnimSequence* Clip=nullptr;
    float Phase=0,Weight=1;
    EDEArticulation Mask=EDEArticulation::Full;
};
struct FDEShaft
{
    // In metres relative to the anatomical actor root. Visual prop and both gloves share these values.
    Demi::V Center{},Direction{1,0,0},Side{0,1,0};
    float Gap=.191f,Alpha=0,Support=1;
    // Separate left-hand effector in actor space for a thrown object or summoning gesture.
    Demi::V FreePalm{};
    float Carry=0;
    // The stagger can move the torso before a two-handed weapon has shed its momentum.
    float Settle=0;
    float Roll=0;
    bool Axe=false;
    float Driven=0;
    FVector FrontPad=FVector(-.6,-1.8,-9.8);
    FVector RearPad=FVector(.6,-1.8,-9.8);
};
// Packets are copied to the anim proxy. Clip ownership stays with a reflected asset collection.
struct FDEMotionPacket
{
    static constexpr int FaceCount=Demi::Expression::RawCount;
    FName NameOfControl[FaceCount]{};
    float Control[FaceCount]{};
    bool EmitFace=false;
    enum {MaxLayers=9};
    FDELayer Layers[MaxLayers]{};
    int32 Count=0;
    uint32 Take=0;
    float Fade=.1f,Delta=1.f/60,Elapsed=0;
    bool CutToPose=false,Shape=false,King=false,Airborne=false,TrackBoots=false,Cloth=true,CarryStride=false;
    bool SettleLegs=false;
    float AimYaw=0,AimPitch=0,SpineYaw=0,Lean=0,FloorRise=0,WaistOffset=0;
    float Response=0,GroundLevel=0,Bank=0;
    Demi::V Push{},Slope{},Displacement{};
    // Direction and angular arc of the actual displacement in a stride, relative to the muzzle.
    Demi::PadDrive::Snare Haul;
    Demi::V PawArc{1,0,0};
    Demi::Footprint Bedding;
    float PawTurn=0,Protraction=0;
    int8 PawGait=-1;
    bool ReadSoles=false;
    float Turn=0,ArtistYaw=90,Wind=1;
    Demi::Root Root{};
    FDEShaft Shaft;
    // In actor space. The articulated skull and both antlers are rigidly
    // bound to Helm. This channel is only used by the voluntary finish.
    float HelmFree=0;
    Demi::V HelmAt{};
    FQuat HelmRotation=FQuat::Identity;
    void Add(UAnimSequence* Clip,float NormalTime,float Weight=1,EDEArticulation Mask=EDEArticulation::Full)
    {
        if(!Clip||Weight<.0001f||Count>=MaxLayers)return;
        Layers[Count++]={Clip,Demi::Sat(NormalTime),Demi::Sat(Weight),Mask};
    }
};
