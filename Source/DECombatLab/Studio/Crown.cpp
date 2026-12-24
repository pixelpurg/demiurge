#include "Studio/DEPerformer.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GroomAsset.h"
#include "GroomComponent.h"
#include "GroomInstance.h"
#include "RenderingThread.h"
#include "Materials/MaterialInterface.h"
#include "Rendering/SkeletalMeshRenderData.h"

namespace
{
int Fallback(USkeletalMeshComponent* Body,bool Visible);
}

// Close review uses the detailed strand representation. The shoulder camera and normal play
// use one skinned card mesh so the encounter does not pay for a strand pass at a few pixels.
bool ADEPerformer::PortraitHair(bool Enabled)
{
    if(Persona!=EDEFigure::Traveler)return false;
    if(Detail==Enabled)return true;
    if(Enabled&&Hair.IsEmpty())
    {
        auto* Mesh=Body->GetSkeletalMeshAsset();
        int32 Index=Body->GetBoneIndex(TEXT("Helm"));
        if(!Mesh||Index<0)return false;
        Home=FTransform(Mesh->GetComposedRefPoseMatrix(Index)).Inverse();
        TArray<UGroomAsset*> Pieces;
        const bool Fresh=Body->GetMaterialIndex(TEXT("Sol Silk"))!=INDEX_NONE;
        const TCHAR* Labels[]={TEXT("Sunwaves"),TEXT("Chin"),TEXT("Whiskers"),TEXT("Mistral"),TEXT("Rouan"),TEXT("Auburn")};
        for(int I=0;I<3;++I)
        {
            FString Key=FString::Printf(TEXT("/Game/Elder/%s/GR_%s"),Fresh?TEXT("Regalia"):TEXT("Gear"),Labels[I+(Fresh?3:0)]);
            auto* Strands=LoadObject<UGroomAsset>(nullptr,*Key);
            if(!Strands)return false;
            Pieces.Add(Strands);
        }
        auto* Shader=LoadObject<UMaterialInterface>(nullptr,Fresh?TEXT("/Game/Elder/Materials/M_SolCrown"):TEXT("/Game/Elder/Materials/M_Sunwaves"));
        if(!Shader)return false;
        for(auto* Piece:Pieces)
        {
            UGroomComponent* Fibers=NewObject<UGroomComponent>(this);
            Fibers->SetupAttachment(Body,TEXT("Helm"));
            Fibers->AttachmentName=TEXT("Helm");
            Fibers->SetRelativeTransform(Home);
            Fibers->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Fibers->SetCanEverAffectNavigation(false);
            Fibers->SetLightingChannels(true,true,false);
            Fibers->SetGroomAsset(Piece);
            Fibers->SetMaterial(0,Shader);
            Fibers->SetCastShadow(true);
            Fibers->RegisterComponent();
            Hair.Add(Fibers);
        }
    }
    for(UGroomComponent* Fibers:Hair)
    {
        Fibers->SetVisibility(Enabled);
        Fibers->SetComponentTickEnabled(Enabled);
    }
    // Geometry streams in after the scene proxies exist. Keep the low-cost hair
    // live until each group has produced strands on consecutive rendered frames.
    StrandFrames.Reset();
    if(Enabled)StrandFrames=MakeShared<TAtomic<int32>,ESPMode::ThreadSafe>(0);
    const int32 Count=Fallback(Body,true);
    Detail=Enabled;
    UE_LOG(LogTemp,Display,TEXT("DMLAB portrait hair %d: %d grooms, %d sections, socket %s"),int(Enabled),Hair.Num(),Count,*Home.GetLocation().ToString());
    return Count>0;
}
namespace
{
int Fallback(USkeletalMeshComponent* Body,bool Visible)
{
    // FBX imports may repack the LOD into different sections. Match by dye.
    auto* Render=Body->GetSkeletalMeshAsset()->GetResourceForRendering();
    int32 Count=0;
    if(!Render)return false;
    for(int32 L=0;L<Render->LODRenderData.Num();++L)
    {
        const auto& Sections=Render->LODRenderData[L].RenderSections;
        for(int32 I=0;I<Sections.Num();++I)
        {
            const int32 Material=Sections[I].MaterialIndex;
            UMaterialInterface* Choice=Body->GetMaterial(Material);
            if(!Choice)continue;
            const FString Title=Choice->GetName();
            if(Title.Contains(TEXT("Pilgrim_Locks"))||Title.Contains(TEXT("Pilgrim_Strands"))||Title.Contains(TEXT("Sol_Silk")))
            {
                if(Body->IsMaterialSectionShown(Material,L)!=Visible)
                {
                    Body->ShowMaterialSection(Material,I,Visible,L);
                    UE_LOG(LogTemp,Display,TEXT("DMLAB cards %d section %d frame %llu"),int(Visible),I,GFrameCounter);
                }
                ++Count;
            }
        }
    }
    return Count;
}
}
void ADEPerformer::FaceHair()
{
    if(Hair.Num()!=3)return;
    if(StrandFrames.IsValid())
    {
        if(StrandFrames->Load()>=4)
        {
            Fallback(Body,false);
            StrandFrames.Reset();
        }
        else
        {
            TArray<TRefCountPtr<FHairGroupInstance>,TInlineAllocator<3>> Instances;
            for(UGroomComponent* Fiber:Hair)
            {
                if(!Fiber->GetSceneProxy()||Fiber->IsPSOPrecaching()||!Fiber->GetGroupCount()){Instances.Reset();break;}
                for(uint32 I=0;I<Fiber->GetGroupCount();++I)Instances.Emplace(Fiber->GetGroupInstance(int32(I)));
            }
            if(Instances.Num())
            {
                // No UObject or raw actor lifetime is shared with the render thread.
                ENQUEUE_RENDER_COMMAND(DETravelHair)(
                    [Groups=MoveTemp(Instances),Ready=StrandFrames](FRHICommandListImmediate&)
                {
                    for(const auto& Group:Groups)
                    {
                        const auto* Data=Group->GetHairData();
                        if(!Data||Group->GetHairGeometry()!=EHairGeometryType::Strands||!Data->GetActiveStrandsCurveCount())
                        {
                            Ready->Store(0);return;
                        }
                    }
                    Ready->Store(Ready->Load()+1);
                });
            }
        }
    }
    const auto& A=Expression.value;
    double Open=A[Demi::Expression::Exhale],Tight=A[Demi::Expression::Press],Lip=A[Demi::Expression::Sneer];
    const FVector JawAxis(0,-3.6,14.2+162.3);
    using E=Demi::Expression;
    const double Lift=.5*(A[E::SnarlL]+A[E::SnarlR]),Draw=.5*(A[E::DrawL]+A[E::DrawR]);
    const double Roll=(A[E::SnarlR]-A[E::SnarlL])*.037;
    FQuat Turn(FVector::ForwardVector,Open*.054+Draw*.0043);
    const FVector Translate=JawAxis-Turn.RotateVector(JawAxis)+FVector(0,-.036*Tight,.081*Tight-.063*Draw);
    Hair[1]->SetRelativeTransform(FTransform(Turn,Translate)*Home);
    const FQuat Splay(FVector::RightVector,Roll);
    const FVector Center(0,-14.55,172.71);
    const FVector LipDelta=Center-Splay.RotateVector(Center)+FVector(0.,-.052*Tight,-.037*Open+.164*Lip+.132*Lift);
    Hair[2]->SetRelativeTransform(FTransform(Splay,LipDelta)*Home);
}
