#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProceduralMeshComponent.h"
#include "Motion/EdgeTracks.h"
#include "Motion/BladeWake.h"
#include "DELightPaint.generated.h"
class UProceduralMeshComponent;
namespace DEPaint
{
using Demi::V;
using Tint=FLinearColor;
inline Tint Alpha(Tint Base,float Weight){Base.A*=Demi::Sat(Weight);return Base;}
inline Tint MixColor(Tint A,Tint B,float T){return FMath::Lerp(A,B,Demi::Sat(T));}
struct FView
{
    V right{0,1,0},up{.694f,0,.72f},toEye{-.72f,0,.694f};
    V eye{};
    float time=0;
    void Align(FVector Location,FRotator Rotation,float Clock);
};
struct FSheet
{
    UProceduralMeshComponent* Mesh=nullptr;
    FView Camera;
    TArray<FVector> Vertices,Normals;
    TArray<FVector2D> UV;
    TArray<FLinearColor> Paint;
    TArray<FProcMeshTangent> Tangents;
    int Capacity=0,Used=0;
    bool Textured=false,Lit=false;
    static FVector2D Cell(int Index,float U,float W);
    void Begin(const FView& View){Camera=View;Used=0;}
    void Grow(int Target);
    void End();
    void Quad(V A,V B,V C,V D,Tint CA,Tint CB,Tint CC,Tint CD,int Tile=63,float Start=0,float Finish=1);
    void Brush(V Origin,V Right,V Up,Tint Color,int Tile=63);
    void Flare(V Origin,float Radius,Tint Color,int Tile=49,float Turn=0,float Aspect=1);
    void Strip(V A,V B,float R1,float R2,Tint First,Tint Last,int Tile=63);
    void Line(V A,V B,float R,Tint Color,int Tile=63){Strip(A,B,R,R,Color,Color,Tile);}
    void Arc(V Center,float Radius,float HalfWidth,float Start,float Finish,Tint Inner,Tint Outer,int Parts=44);
    void Facet(V P,V Along,V Side,float Boost,Tint Color);
};
}
UCLASS(NotBlueprintable)
class DECOMBATLAB_API ADELightPaint final : public AActor
{
    GENERATED_BODY()
public:
    ADELightPaint();
    bool Prepare();
    void Begin(FVector Eye,FRotator Facing,float Time);
    int End();
    UPROPERTY(Transient) TArray<TObjectPtr<UProceduralMeshComponent>> PaintComponents;
    DEPaint::FSheet Mist,Fire,Steel,Light,Silk,Cloud,HiddenEdge,Blood;
    DEPaint::FView View;
    void Palette(float Age);
    void StormWake(const Demi::BladeWake& Trace);
    void FallingEdge(const Demi::WakeNode& A,const Demi::WakeNode& B);
    void TemperedEdge(const Demi::WakeNode& A,const Demi::WakeNode& B);
    void Afterimage(const Demi::BladeWake& Trace,bool Danger=false);
};
