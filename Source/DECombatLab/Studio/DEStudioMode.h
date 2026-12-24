#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Studio/DEPerformer.h"
#include "Studio/LightRig.h"
#include "Motion/LabData.h"
#include "Motion/SweptContact.h"
#include "DEStudioMode.generated.h"

class ACameraActor;
class UProceduralMeshComponent;
class ADEElderGate;
class ADELightPaint;
namespace DEStudio
{
struct FShot
{
    const char *Title,*Animation;
    int Kind;
    float Time,Angle,Down,Span,Height;
    float Forward=0,NearGuard=0,Flight=-1,Run=0;
};
}
UCLASS(NotBlueprintable)
class DECOMBATLAB_API ADEStudioMode final : public AGameModeBase
{
    GENERATED_BODY()
public:
    ADEStudioMode();
    virtual void BeginPlay()override;
    virtual void Tick(float Seconds)override;
private:
    UPROPERTY(Transient) TObjectPtr<UDELibrary> CastList;
    UPROPERTY(Transient) TObjectPtr<ACameraActor> Lens;
    UPROPERTY(Transient) TArray<TObjectPtr<ADEPerformer>> Models;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Ground;
    UPROPERTY(Transient) TObjectPtr<ADEElderGate> Garden;
    UPROPERTY(Transient) TObjectPtr<ADELightPaint> Palette;
    DEStudio::FDaylight Light;
    Demi::LabData Files;
    FString Folder,Chosen;
    FString Shot;
    TArray<DEStudio::FShot> Score;
    TArray<FString> Titles;
    bool LoadSheet(const FString& Label);
    const DEStudio::FShot& View()const;
    int32 Index=-1,Frame=0,Delay=0,Written=0;
    bool Silent=false,Running=false,Pending=false,Glade=false;
    bool Collision=false;
    Demi::Contact Measure;
    FVector Initial[4]{};
    FString ResponseRows;
    void MeasureResponse();
    void ResponseFrame();
    bool Prepare();
    bool Next();
    void FramePose();
    void Clearing();
};
