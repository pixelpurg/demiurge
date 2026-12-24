#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DEContactShade.generated.h"

class UDecalComponent;
class UMaterialInstanceDynamic;
class ADEPracticeMode;

UCLASS(NotBlueprintable)
class DECOMBATLAB_API ADEContactShade final : public AActor
{
    GENERATED_BODY()
public:
    ADEContactShade();
    bool Prepare(ADEPracticeMode& Battle);
    virtual void Tick(float DeltaSeconds)override;
private:
    UPROPERTY(Transient) TObjectPtr<ADEPracticeMode> Field;
    UPROPERTY(Transient) TArray<TObjectPtr<UDecalComponent>> Marks;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Shades;
    TArray<float> Density;
    static constexpr int Slots=10;
    int32 Scars=0;
    void WeatheredSoil();
    void Set(int32 Number,FVector At,float Angle,float Side,float Along,float Depth,float Amount);
};
