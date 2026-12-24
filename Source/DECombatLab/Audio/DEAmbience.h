#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Audio/Field.h"
#include "DEAmbience.generated.h"

class USoundWaveProcedural;
class UAudioComponent;
struct FDEStream;

// A single clock for percussion, music, ambience and timed contacts. Graphics work never advances a music cursor.
UCLASS(NotBlueprintable)
class DECOMBATLAB_API ADEAmbience final : public AActor
{
    GENERATED_BODY()
public:
    ADEAmbience();
    bool Open();
    bool Strike(Demi::Cue Sound);
    void SetScene(const Demi::MixState& Scene);
    uint64 Rendered()const;
    void SavePreview()const;
    virtual void EndPlay(const EEndPlayReason::Type Reason)override;
private:
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Speaker;
    UPROPERTY(Transient) TObjectPtr<USoundWaveProcedural> Wave;
    TSharedPtr<FDEStream,ESPMode::ThreadSafe> Transport;
};
