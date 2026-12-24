#include "Ground/DEContactShade.h"
#include "Practice/DEPracticeMode.h"
#include "Components/DecalComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

using namespace Demi;

ADEContactShade::ADEContactShade()
{
    // Wait for all parallel skeletal evaluations. Project the actual animated
    // contact points instead of the actor centre from the preceding frame.
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PostUpdateWork;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Receiver")));
}
bool ADEContactShade::Prepare(ADEPracticeMode& Battle)
{
    Field=&Battle;
    auto* Parent=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Elder/Materials/M_Contact"));
    if(!Parent)return false;
    for(auto& Body:Field->Models)
    {
        AddTickPrerequisiteComponent(Body->Body);
        Body->Body->SetReceivesDecals(false);
        Body->Prop->SetReceivesDecals(false);
        Body->Pinions->SetReceivesDecals(false);
    }
    auto* Soil=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Elder/Materials/M_Fracture"));
    if(!Soil)return false;
    for(int I=0;I<=Actors;++I)
    {
        if(I==Actors)Scars=Marks.Num();
        int Count=I==Actors?Slots:(I>=Hounds&&I<Guests?5:3);
        for(int J=0;J<Count;++J)
        {
            auto* D=NewObject<UDecalComponent>(this);
            D->SetupAttachment(RootComponent);
            D->SetMobility(EComponentMobility::Movable);
            D->DecalSize=FVector(1.);
            D->SetSortOrder(I==Actors?-1:1+J);
            D->SetFadeScreenSize(.001f);
            D->SetVisibility(false);
            D->SetDecalMaterial(I==Actors?Soil:Parent);
            D->RegisterComponent();
            auto* Shader=D->CreateDynamicMaterialInstance();
            if(!Shader)return false;
            Marks.Add(D);Shades.Add(Shader);Density.Add(-1);
        }
    }
    return true;
}
void ADEContactShade::Set(int32 Number,FVector At,float Angle,float Side,float Along,float Depth,float Amount)
{
    const bool Active=Amount>.017f;
    UDecalComponent* D=Marks[Number];
    if(Active)
    {
        D->SetWorldTransform(FTransform(FRotator(-90,Angle,0),At,FVector(Depth,Side,Along)));
        if(FMath::Abs(Density[Number]-Amount)>.012f)
        {
            static const FName Strength(TEXT("Strength"));
            Shades[Number]->SetScalarParameterValue(Strength,Amount);
            Density[Number]=Amount;
        }
    }
    if(Active!=D->IsVisible())D->SetVisibility(Active);
}
void ADEContactShade::WeatheredSoil()
{
    static const FName Reach(TEXT("Radius")),Carbon(TEXT("Soot"));
    const float Time=Field->Battle->clock;
    int32 Slot=Scars;
    for(int32 I=Field->Paint.Earth.Num()-1;I>=0&&Slot<Scars+Slots;--I)
    {
        const auto& Scar=Field->Paint.Earth[I];
        float Age=Time-Scar.Born;
        if(Age<0||Age>=Scar.Life)continue;
        const float Strength=Scar.Depth*(1-Ease(.46f*Scar.Life,Scar.Life,Age));
        const float Span=Scar.Span*100;
        Shades[Slot]->SetScalarParameterValue(Reach,.135f+.935f*Ease(0,Scar.Soot?.478f:.166f,Age));
        Shades[Slot]->SetScalarParameterValue(Carbon,Scar.Soot?1.f:0.f);
        Set(Slot++,DEStudio::Cm(Scar.At),Scar.Yaw,Span,Span*(Scar.Soot?1.f:.873f),47.f,Strength);
    }
    while(Slot<Scars+Slots)Set(Slot++,FVector::ZeroVector,0,0,0,0,0);
}
void ADEContactShade::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!Field||!Field->Live||!Field->Battle)return;
    WeatheredSoil();
    const auto& B=*Field->Battle;
    static const FName Paws[]={TEXT("fingers_L"),TEXT("fingers_R"),TEXT("toes_L"),TEXT("toes_R")};
    static const FName Boots[]={TEXT("Foot_L"),TEXT("Foot_R")};
    static const FName Pelvis(TEXT("Hips")),Spine(TEXT("spine_02"));
    int Mark=0;
    for(int I=0;I<Actors;++I)
    {
        bool Beast=I>=Hounds&&I<Guests;
        int Legs=Beast?4:2;
        const auto& F=B.bodies[I];
        auto* Actor=Field->Models[I].Get();
        auto* Mesh=Actor->Body.Get();
        const bool Solo=Field->Reviewing()&&Field->Viewer.Angle==2&&I!=Hero;
        bool Active=!Solo&&F.exists&&!Actor->IsHidden()&&F.lift<2.46f;
        if(!Active)
        {
            for(int K=0;K<=Legs;++K)Set(Mark++,FVector::ZeroVector,0,0,0,0,0);
            continue;
        }
        float Width=Beast?1.f:F.root.size;
        // Match the rendered corpse and its ballistic clearance. A dead
        // body's simulation root remains where the hit was awarded.
        const bool Falling=!F.live()&&F.descent.mortal;
        float FadeOut=F.live()?1.f:F.visible;
        if(Falling&&Beast)FadeOut*=1-Ease(.026f,.111f,F.dead);
        float Facing=F.live()?F.dir().yaw()*(180/Pi):float(Actor->GetActorRotation().Yaw);
        V Hip=DEStudio::Meters(Mesh->GetSocketLocation(Beast?Spine:Pelvis));
        float Lift=Falling?F.descent.jump(F.dead,F.dropFrom):FMath::Max(0.f,F.lift);
        float Broad=1.f+.34f*Lift;
        float Fall=F.live()?0:Ease(.14f,.81f,F.dead);
        V Mid=Mix(Hip,F.live()?F.at():DEStudio::Meters(Actor->GetActorLocation()),.29f);
        Set(Mark++,DEStudio::Cm(B.map.project(Mid)),Facing,
            (Beast?61.f:64.f)*Width*Broad,(Beast?126.f:83.f+Fall*48.f)*Width*Broad,
            24*Width,(Beast?.36f:.319f)*FadeOut*(1-Ease(.05f,2.45f,Lift)));
        for(int Leg=0;Leg<Legs;++Leg)
        {
            auto Bone=Mesh->GetSocketTransform(Beast?Paws[Leg]:Boots[Leg]);
            FVector Sole=Beast?Bone.GetLocation()-FVector(0,0,5.2):Bone.TransformPosition(FVector(0,-3,-11.8));
            V Point=DEStudio::Meters(Sole);
            V Land=B.map.project(Point);
            float Above=FMath::Max(0.f,Point.z-Land.z)/Width;
            float Gain=1+Above*1.71f;
            float Light=.76f*(1-Ease(.018f,Beast?.19f:.265f,Above));
            Set(Mark++,DEStudio::Cm(Land),Facing,(Beast?18.8f:22.4f)*Width*Gain,
                (Beast?26.7f:38.1f)*Width*Gain,17.f*Width,Light*FadeOut);
        }
    }
}
