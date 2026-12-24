#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraActor.h"
#include "Ground/Lens.h"
#include "Ground/Readout.h"
#include "Practice/Desk.h"
#include "Simulation/Exchange.h"
#include "Practice/Performance.h"
#include "Practice/ScreenTake.h"
#include "Practice/Effects.h"
#include "Practice/Trial.h"
#include "Practice/Soundscape.h"
#include "Studio/LightRig.h"
#include "DEPracticeMode.generated.h"

class ACameraActor;
class ADEElderGate;
class UTexture2D;
class ADEPracticeMode;
class UFont;
UCLASS(NotBlueprintable)
class DECOMBATLAB_API ADEFieldEye final : public ACameraActor
{
    GENERATED_BODY()
public:
    float Gate=-1.f;
    virtual void CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult)override;
};

UCLASS(NotBlueprintable)
class DECOMBATLAB_API ADEFieldController final : public APlayerController
{
    GENERATED_BODY()
public:
    ADEFieldController();
    virtual bool InputKey(const FInputKeyEventArgs& Params)override;
    virtual void FlushPressedKeys()override;
};
UCLASS(NotBlueprintable)
class DECOMBATLAB_API ADEFieldHUD final : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD()override;
    bool Acquire();
    UPROPERTY(Transient) TObjectPtr<UFont> Antiqua;
    UPROPERTY(Transient) TObjectPtr<UFont> Plain;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Atlas;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Temper;
    UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> Emblems;
};
UCLASS(NotBlueprintable)
class DECOMBATLAB_API ADEPracticeMode final : public AGameModeBase
{
    GENERATED_BODY()
public:
    ADEPracticeMode();
    virtual void BeginPlay()override;
    virtual void Tick(float Seconds)override;
    virtual void EndPlay(const EEndPlayReason::Type Cause)override;
    bool Key(FKey Button,EInputEvent Event);
    void Released();
    void Pause(bool Menu,bool Map);
    void Start(bool Pack);
    void Viewport(float Delta);
    void Look(float Delta,bool Reset);
    void Preset();
    bool Live=false,Quiet=false;
    float Splash=0,RealFPS=60,Busy=0,Tint=0,Shade=0;
    int32 Frames=0,Setup=0,LastImpulse=-1;
    unsigned Seed=0;
    UPROPERTY(Transient) TObjectPtr<ADEFieldController> Driver;
    UPROPERTY(Transient) TObjectPtr<UDELibrary> CastList;
    UPROPERTY(Transient) TObjectPtr<ACameraActor> Eye;
    UPROPERTY(Transient) TArray<TObjectPtr<ADEPerformer>> Models;
    UPROPERTY(Transient) TObjectPtr<ADEElderGate> Garden;
    UPROPERTY(Transient) TObjectPtr<ADELightPaint> Palette;
    UPROPERTY(Transient) TObjectPtr<ADEAmbience> Mixer;
    DEStudio::FDaylight Light;
    DEPlay::FDesk Desk;
    DEPlay::FTrial Trial;
    DEPlay::FEffects Paint;
    DEPlay::FPlayerPose Poses[Demi::Actors];
    DEPlay::FSoundscape Score;
    Demi::LabData Files;
    Demi::Pulse Heart;
    Demi::FrameInput Keys;
    Demi::Pointing Cursor{},Prior{};
    Demi::Follow CameraRig;
    Demi::ThreatPlate Threat;
    TUniquePtr<Demi::Fight> Battle;
    // The live battle stays untouched in its own allocation until the review is closed.
    TUniquePtr<Demi::Fight> Result;
    Demi::Exchange History;
    DEPlay::FScreenTake ScreenTake;
    Demi::Pulse ReviewPulse;
    bool Holding=false;
    float Playback=.5f;
    struct FReviewCamera
    {
        Demi::Glide Target;
        float Yaw=0,Pitch=0,Distance=0,Clock=0;
        int Angle=0,Zoom=0,Rival=1,LocalWheel=0;
        bool Clean=false,NeedCut=true,Silk=false;
        DEPlay::FPlayerPose LivePoses[Demi::Actors];
        TArray<DEPlay::FResidue> LiveParticles;
        TArray<DEPlay::FEarthmark> LiveEarth;
        Demi::Follow OriginalCamera;
        Demi::Expression LiveFace;
        bool Reframe=false;
        float Wound=0,Healing=0;
        int Attempt=-1;
        bool Waiting=false,Complete=false;
    } Viewer;
    bool Rehearsing()const{return Reviewing()&&Viewer.Attempt>=0;}
    void TryMoment();
    void ReturnToTape();
    void Rehearse(float Delta);
    void ChangeAngle(int Angle);
    void ReviewView(float Delta,bool Reset);
    bool Reviewing()const{return Result.IsValid();}
    bool ReviewKey(FKey Key);
    bool Watch(int Tick);
    bool Seek(int Tick);
    void LeaveReview();
    void ReviewStep(float Seconds);
    DEPlay::FPane Rail()const;
private:
    FDelegateHandle Sleep;
    TSet<FKey> Held;
    bool Prepare();
    void Actions();
    void PlayerStep(float Delta);
    bool CheckControls();
    bool Press(FKey Name);
    bool Choose(FKey Name);
    void Events();
    void Animate(float Delta,bool Reset);
    void FocusLoss();
    int32 QuietFrames=0;
    double LastTime=0;
};
