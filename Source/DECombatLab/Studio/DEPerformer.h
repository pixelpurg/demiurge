#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Motion/MotionPacket.h"
#include "Motion/Hands.h"
#include "Motion/TakeCatalog.h"
#include "DEPerformer.generated.h"

class USkeletalMeshComponent;
class UStaticMeshComponent;
class UAnimSequence;
class USkeletalMesh;
class UStaticMesh;

namespace DEStudio
{
    using Demi::V;
    inline FVector Cm(V P){return FVector(100.*P.x,100.*P.y,100.*P.z);}
    inline V Meters(FVector Point){return {float(Point.X*.01),float(Point.Y*.01),float(Point.Z*.01)};}
    inline FRotator Facing(V Direction){return FRotator(0,Direction.yaw()*(180./UE_PI),0);}
    inline FQuat FrameRotation(const Demi::Mount& M){return FRotationMatrix::MakeFromXY(Cm(M.forward),Cm(M.side)).ToQuat();}
    inline Demi::Mount Interpolate(Demi::Mount A,Demi::Mount B,float Weight)
    {
        const auto Q=FQuat::Slerp(FrameRotation(A),FrameRotation(B),Weight).GetNormalized();
        Demi::Mount M;
        M.center=Mix(A.center,B.center,Weight);
        M.forward=Meters(100.*Q.GetAxisX());M.side=Meters(100.*Q.GetAxisY());
        M.slide=Demi::Mix(A.slide,B.slide,Weight);M.grip=Demi::Mix(A.grip,B.grip,Weight);
        M.axeSpan=Demi::Mix(A.axeSpan,B.axeSpan,Weight);
        M.roll=A.roll+Demi::AngleDelta(A.roll,B.roll)*Weight;
        return M;
    }
}
enum class EDEFigure : uint8 { Traveler, Warden, Greywatch };

UCLASS()
class DECOMBATLAB_API UDELibrary : public UObject
{
    GENERATED_BODY()
public:
    // Caches imported clips once for the whole encounter, including all copies and subsequent attempts.
    bool LoadCast();
    static const Demi::Take* Find(EDEFigure Who,const char* Name);
    UAnimSequence* Load(const Demi::Take* Entry);
    UAnimSequence* Clip(EDEFigure Who,const char* Name){return Load(Find(Who,Name));}
    UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequence>> Motion;
    UPROPERTY(Transient) TArray<TObjectPtr<USkeletalMesh>> Skins;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMesh>> Weapons;
    UPROPERTY(Transient) TObjectPtr<USkeletalMesh> Wings;
    UPROPERTY(Transient) TObjectPtr<USkeletalMesh> Ascendant;
    bool FieldDress=false;
};

struct FDEPerformance
{
    FDEMotionPacket Body;
    Demi::Mount Grip;
    float FlightAge=-1,Dive=-1,Fall=0,Ash=0,Pace=0,GripAlpha=1;
    float CloakInflate=1;
    bool Rush=false;
    bool Drop=false;
    FTransform FallenWeapon=FTransform::Identity;
    Demi::Expression::Stimulus Face;
    const Demi::Expression* RecordedFace=nullptr;
};

UCLASS(NotBlueprintable)
class DECOMBATLAB_API ADEPerformer final : public AActor
{
    GENERATED_BODY()
public:
    ADEPerformer();
    bool Bind(UDELibrary* InLibrary,EDEFigure Figure,AActor* Stage);
    void Perform(const FDEPerformance& Input);
    void Wake(bool Active);
    void BreakPelt(Demi::V Contact,float Travel);
    bool PortraitHair(bool Enabled);
    void Listen(float Delta,const Demi::Expression::Stimulus& Face);
    FVector Palm(bool Main)const;
    FVector GripWorld(bool Main)const;
    FVector Marker(FName Bone)const;
    void LogFit(const FString& Label)const;
    EDEFigure Persona=EDEFigure::Traveler;
    UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> Body;
    UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> Pinions;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Prop;
    UPROPERTY(Transient) TObjectPtr<UDELibrary> Library;
    Demi::Expression Expression;
    Demi::Mount Grasp;
private:
    bool Awake=true,WasKing=false,NeedsFirstPose=true;
    bool Torn=false;
    UPROPERTY(Transient) TArray<TObjectPtr<class UMaterialInterface>> FatalPelt;
    float Charcoal=-1;
    UPROPERTY(Transient) TArray<TObjectPtr<class UGroomComponent>> Hair;
    TSharedPtr<TAtomic<int32>,ESPMode::ThreadSafe> StrandFrames;
    FTransform Home;
    bool Detail=false;
    void FaceHair();
    void Wings(const FDEPerformance& Input);
    FName Shapes[Demi::Expression::Count]{};
    FName FacialChannels[FDEMotionPacket::FaceCount]{};
    FName Feather[7]{};
    FName Forelock[3]{};
    FVector2D HairOffset=FVector2D::ZeroVector,HairRate=FVector2D::ZeroVector;
    FName Fingers[2]{};
    static FName Shape(USkeletalMesh* Rig,const char* Label);
};
