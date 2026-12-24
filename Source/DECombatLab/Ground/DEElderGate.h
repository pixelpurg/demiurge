#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Ground/Survey.h"
#include "DEElderGate.generated.h"

class UProceduralMeshComponent;
class UHierarchicalInstancedStaticMeshComponent;
class UMaterialInterface;
class UPrimitiveComponent;
class UMaterialInstanceDynamic;

UCLASS(NotBlueprintable)
class DECOMBATLAB_API ADEElderGate final : public AActor
{
    GENERATED_BODY()
public:
    ADEElderGate();
    bool Sow(const Demi::Survey& Land);
    void DistantView(bool Open);
    void Profile(int32 Choice);
    void Sightline(Demi::V Follow,Demi::V Rival,bool Nearby,float Delta=0,float Time=0);
    void Features(bool Trees,bool Banks);
    UPROPERTY(Transient) TArray<TObjectPtr<UProceduralMeshComponent>> Soil;
    UPROPERTY(Transient) TArray<TObjectPtr<UProceduralMeshComponent>> Streams;
    UPROPERTY(Transient) TArray<TObjectPtr<UHierarchicalInstancedStaticMeshComponent>> Plants;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Canopy;
private:
    UPROPERTY(Transient) TArray<TObjectPtr<UProceduralMeshComponent>> Meadow;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Rushes;
    Demi::V Loiter{};
    UPROPERTY(Transient) TArray<TObjectPtr<UPrimitiveComponent>> Horizon;
    bool TreeLine(const Demi::Survey& Land,UMaterialInterface* SoilShader);
    bool Stubble(const Demi::Survey& Land);
    TArray<int32> Density;
    bool Earth(const Demi::Survey& Land,int Row,int Col,int Span,bool Water,UMaterialInterface* Surface);
    bool Plant(const Demi::Survey& Land,const Demi::Stand& Group);
};
