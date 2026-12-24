#include "Studio/DEPerformer.h"
#include "Motion/DEMotionInstance.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Animation/MorphTarget.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace DEStudio;

static const char* DEIdentity(EDEFigure Persona)
{
    switch(Persona)
    {
        case EDEFigure::Traveler:return "Traveler";
        case EDEFigure::Warden:return "Warden";
        default:return "Greywatch";
    }
}
const Demi::Take* UDELibrary::Find(EDEFigure Who,const char* Name)
{
    if(!Name||!Name[0])return nullptr;
    for(const auto& Record:Demi::Catalog)
    {
        if(std::strcmp(Record.actor,DEIdentity(Who)))continue;
        if(!std::strcmp(Name,Record.name)||!std::strcmp(Name,Record.action))return &Record;
    }
    return nullptr;
}
UAnimSequence* UDELibrary::Load(const Demi::Take* Entry)
{
    if(!Entry)return nullptr;
    const int32 Index=int32(Entry-Demi::Catalog);
    if(Motion.Num()==0)Motion.SetNum(UE_ARRAY_COUNT(Demi::Catalog));
    if(!Motion.IsValidIndex(Index))return nullptr;
    if(!Motion[Index])Motion[Index]=LoadObject<UAnimSequence>(nullptr,UTF8_TO_TCHAR(Entry->source));
    return Motion[Index].Get();
}
bool UDELibrary::LoadCast()
{
    Skins.Reset();Weapons.Reset();Ascendant=nullptr;
    // These switches keep controlled studio comparisons on a common lab rig.
    const bool LegacyFace=FParse::Param(FCommandLine::Get(),TEXT("DEClassicFace"));
    FieldDress=FParse::Param(FCommandLine::Get(),TEXT("DEFieldKit"))||LegacyFace;
    const bool Plates=!FieldDress&&!FParse::Param(FCommandLine::Get(),TEXT("DEFitArms"));
    const bool OriginalFit=FParse::Param(FCommandLine::Get(),TEXT("DEFirstFitting"));
    const bool Dawn=Plates&&!OriginalFit;
    const bool Stag=Dawn&&!FParse::Param(FCommandLine::Get(),TEXT("DECompareStag"));
    for(const TCHAR* Path:{
        Dawn?TEXT("/Game/Elder/Actors/Traveler/SK_TravelerC"):Plates?TEXT("/Game/Elder/Actors/Traveler/SK_Wayfarer"):LegacyFace?
            TEXT("/Game/Elder/Actors/Traveler/SK_Traveler"):TEXT("/Game/Elder/Actors/Traveler/SK_TravelerActing"),
        Stag?TEXT("/Game/Elder/Actors/Warden/SK_WardenC"):Plates?TEXT("/Game/Elder/Actors/Warden/SK_Sentry"):TEXT("/Game/Elder/Actors/Warden/SK_Warden"),
        TEXT("/Game/Elder/Actors/Greywatch/SK_Greywatch")})
    {
        USkeletalMesh* Mesh=LoadObject<USkeletalMesh>(nullptr,Path);
        if(!Mesh)return false;
        Skins.Add(Mesh);
    }
    if(Plates)
    {
        Ascendant=LoadObject<USkeletalMesh>(nullptr,Stag?TEXT("/Game/Elder/Actors/Warden/SK_WardenGiantC"):TEXT("/Game/Elder/Actors/Warden/SK_Ascendant"));
        if(!Ascendant||Ascendant->GetSkeleton()!=Skins[1]->GetSkeleton())return false;
    }
    for(const TCHAR* Path:{
        FieldDress?TEXT("/Game/Elder/Gear/SM_Meridian"):TEXT("/Game/Elder/Regalia/SM_Dawnsplitter"),
        FieldDress?TEXT("/Game/Elder/Gear/SM_Harrow"):TEXT("/Game/Elder/Regalia/SM_Blackthorn"),
        FieldDress?TEXT("/Game/Elder/Gear/SM_Hart"):TEXT("/Game/Elder/Regalia/SM_Oath")})
    {
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,Path);
        if(!Mesh)return false;
        Weapons.Add(Mesh);
    }
    Wings=LoadObject<USkeletalMesh>(nullptr,FieldDress?TEXT("/Game/Elder/Gear/SK_Pinions"):
                                                TEXT("/Game/Elder/Gear/SK_Wildflight"));
    return Wings!=nullptr;
}
ADEPerformer::ADEPerformer()
{
    PrimaryActorTick.bCanEverTick=false;
    auto* Pivot=CreateDefaultSubobject<USceneComponent>(TEXT("Feet"));
    SetRootComponent(Pivot);
    Body=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Performer"));
    Prop=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Implement"));
    Pinions=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Pinions"));
    Body->SetupAttachment(Pivot);
    Pinions->SetupAttachment(Pivot);
    Prop->SetupAttachment(Pivot);
    for(auto* Skin:{Body.Get(),Pinions.Get()})
    {
        Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Skin->SetGenerateOverlapEvents(false);
        Skin->SetCanEverAffectNavigation(false);
        Skin->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        Skin->bEnableUpdateRateOptimizations=false;
        Skin->SetCastShadow(true);
    }
    Prop->SetGenerateOverlapEvents(false);
    Prop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Prop->SetCanEverAffectNavigation(false);
    Pinions->SetVisibility(false);
}
FName ADEPerformer::Shape(USkeletalMesh* Rig,const char* Label)
{
    const FString Tail=UTF8_TO_TCHAR(Label);
    for(const auto& Item:Rig->GetMorphTargets())
        if(Item&&Item->GetName().EndsWith(Tail))return Item->GetFName();
    UE_LOG(LogTemp,Warning,TEXT("DMLAB missing shape %s in %s"),*Tail,*Rig->GetName());
    return NAME_None;
}
bool ADEPerformer::Bind(UDELibrary* InLibrary,EDEFigure Figure,AActor* Stage)
{
    Persona=Figure;Library=InLibrary;
    if(!Library||!Library->Skins.IsValidIndex(int32(Persona)))return false;
    auto* Skin=Library->Skins[int32(Persona)].Get();
    Body->SetSkeletalMesh(Skin);
    Body->SetLightingChannels(true,true,false);
    Prop->SetLightingChannels(true,true,false);
    Pinions->SetLightingChannels(true,true,false);
    if(Persona==EDEFigure::Warden)
    {
        if(!Body->DoesSocketExist(TEXT("Cuirass")))return false;
        Pinions->AttachToComponent(Body,FAttachmentTransformRules::SnapToTargetNotIncludingScale,TEXT("Cuirass"));
    }
    Body->SetRelativeRotation(FRotator(0,Persona==EDEFigure::Greywatch?-90:90,0));
    Body->SetRelativeScale3D(FVector(Persona==EDEFigure::Greywatch?1.535:1.));
    Body->SetAnimInstanceClass(UDEMotionInstance::StaticClass());
    if(!Cast<UDEMotionInstance>(Body->GetAnimInstance()))return false;
    Body->SetBoundsScale(1.32f);
    if(Stage)Body->AddTickPrerequisiteActor(Stage);
    if(Persona==EDEFigure::Greywatch)
    {
        Prop->SetVisibility(false);
        FatalPelt.Reset();
        for(int I=0;I<Body->GetNumMaterials();++I)
        {
            const auto* Live=Body->GetMaterial(I);
            if(!Live)return false;
            const FString Path=TEXT("/Game/Elder/Materials/Dyes/")+Live->GetName()+TEXT("_Rupture");
            auto* Part=LoadObject<UMaterialInterface>(nullptr,*Path);
            if(!Part)return false;
            FatalPelt.Add(Part);
        }
        return true;
    }
    Prop->SetStaticMesh(Library->Weapons[int32(Persona)]);
    if(Persona==EDEFigure::Traveler)
    {
        const bool Reference=FParse::Param(FCommandLine::Get(),TEXT("DEClassicFace"));
        if(!Reference)
        {
            const int SkinSlot=Body->GetMaterialIndex(TEXT("Pilgrim Skin"));
            if(SkinSlot<0||!Body->CreateDynamicMaterialInstance(SkinSlot))return false;
        }
        for(int Index=0;Index<Demi::Expression::Count;++Index)
        {
            if(Reference&&Index>=Demi::Expression::ArchL)continue;
            Shapes[Index]=Shape(Skin,Demi::Expression::ShapeNames[Index]);
            if(Shapes[Index].IsNone())return false;
        }
        int Channel=0;
        Expression.sendControls([&](const char* Key,float)
        {
            if(Channel<FDEMotionPacket::FaceCount)
                FacialChannels[Channel++]=FName(*FString::Printf(TEXT("ctrl_expressions_%s"),UTF8_TO_TCHAR(Key)));
        });
        if(Channel!=FDEMotionPacket::FaceCount)return false;
        Fingers[0]=Shape(Skin,"Gauntlet_L_Grip");Fingers[1]=Shape(Skin,"Gauntlet_R_Grip");
        if(Library->Ascendant)
        {
            int Id=0;
            for(const char* Key:{"LocksWindL","LocksWindR","LocksLift"})
            {
                Forelock[Id]=Shape(Skin,Key);
                if(Forelock[Id++].IsNone())return false;
            }
        }
    }
    else
    {
        Fingers[0]=Shape(Skin,"Gauntlet_L_Grip");Fingers[1]=Shape(Skin,"Gauntlet_R_Grip");
        int I=0;
        for(const char* Key:{"Glide","Lift","Drive","Rake","Fallen"})Feather[I++]=Shape(Library->Wings,Key);
        if(!Library->FieldDress)
            for(const char* Key:{"GustL","GustR"})Feather[I++]=Shape(Library->Wings,Key);
        for(int Index=0;Index<I;++Index)if(Feather[Index].IsNone())return false;
    }
    return true;
}
void ADEPerformer::BreakPelt(Demi::V Contact,float Travel)
{
    // The normal, opaque pelt is left untouched outside the brief tear.
    // Retrying the pack or rewinding over a kill restores its original slots.
    const bool Breaking=Travel>0.f;
    if(Breaking!=Torn)
    {
        for(int I=0;I<FatalPelt.Num();++I)
            Body->SetMaterial(I,Breaking?FatalPelt[I].Get():nullptr);
        Torn=Breaking;
    }
    if(Breaking)Body->SetCustomPrimitiveDataVector4(4,FVector4(Cm(Contact),Travel));
}
void ADEPerformer::Wake(bool Active)
{
    if(Active==Awake)return;
    Awake=Active;
    SetActorHiddenInGame(!Active);
    Body->SetComponentTickEnabled(Active);
    Pinions->SetComponentTickEnabled(Active&&Pinions->IsVisible());
    if(Active){Expression={};NeedsFirstPose=true;}
}
void ADEPerformer::Listen(float Delta,const Demi::Expression::Stimulus& Face)
{
    Expression.tick(Face,Delta);
    if(Detail)FaceHair();
    static const FName Surface(TEXT("Pilgrim Skin"));
    if(auto* Skin=Cast<UMaterialInstanceDynamic>(Body->GetMaterial(Body->GetMaterialIndex(Surface))))
    {
        using E=Demi::Expression;
        const auto& W=Expression.value;
        const auto Half=[&](int Side)
        {
            return FLinearColor(W[E::Knit],Demi::Sat(W[E::CheekL+Side]+.45f*W[E::Squint]),
                Demi::Sat(W[E::FurrowL+Side]+.52f*W[E::Sneer]),1.f);
        };
        static const FName West(TEXT("LeftFace")),East(TEXT("RightFace")),Inhale(TEXT("Breath"));
        Skin->SetVectorParameterValue(West,Half(0));
        Skin->SetVectorParameterValue(East,Half(1));
        Skin->SetVectorParameterValue(Inhale,FLinearColor(W[E::Lift],Expression.stress,W[E::Exhale],1.f));
    }
    for(int I=0;I<Demi::Expression::Count;++I)if(!Shapes[I].IsNone())Body->SetMorphTarget(Shapes[I],Expression.value[I]);
}
void ADEPerformer::Wings(const FDEPerformance& Input)
{
    using Demi::Ease;
    const float Age=Input.FlightAge;
    if(Age<0||Input.Ash>=1)
    {
        if(Pinions->IsVisible())
        {
            Pinions->SetComponentTickEnabled(false);
            Pinions->SetVisibility(false);
        }
        return;
    }
    if(!Pinions->IsVisible())
    {
        if(!Pinions->GetSkeletalMeshAsset())Pinions->SetSkeletalMesh(Library->Wings);
        Charcoal=-1;
        Pinions->SetRelativeLocation(FVector(0,14.3,35.4));
        Pinions->SetVisibility(true);
        Pinions->SetComponentTickEnabled(true);
        Pinions->SetBoundsScale(1.5f);
    }
    if(FMath::Abs(Input.Ash-Charcoal)>.00001f)
    {
        Charcoal=Input.Ash;
        if(Charcoal>0||Pinions->GetNumOverrideMaterials()>0)
            Pinions->SetScalarParameterValueOnMaterials(TEXT("Ash"),Charcoal);
    }
    float T=Input.Dive;
    // Scapula and membrane crest on different beats. Spread first, then let
    // the outer tips catch up. Bank against the armed shoulder before dropping.
    const float Depth=Ease(.078f,.675f,Age);
    Pinions->SetRelativeScale3D(FVector(.033f+.967f*Ease(0,.554f,Age),
        .033f+.967f*Depth,.033f+.967f*Ease(.047f,.63f,Age)));
    const float Air=T>=0?Ease(.188f,.525f,T)*(1-Ease(2.47f,2.765f,T)):0;
    const float Surge=Ease(.09f,.42f,Age)*(1-Ease(.474f,1.027f,Age));
    const float Flutter=Age*3.17f;
    const float Tuck=Input.Rush?.422f:0;
    const float Beat=.61f*std::sin(Flutter)+.39f*std::sin(Flutter*1.81f-.3f);
    // The local X axis spans both wings. Sweep the wrists up behind the
    // collar as it pitches forward, then release them as the sternum rises.
    const float Brace=T>=0?Ease(2.355f,2.69f,T)*(1-Ease(2.968f,3.481f,T)):0;
    const float Bank=Air*(6.8f*std::sin(3.16f*T-1.47f)+1.9f)+1.63f*Beat;
    const float Sway=.72f*std::sin(Flutter-.733f)+2.f*Surge+Air*2.3f*std::sin(7.17f*T)-3.21f*Brace;
    if(Library->FieldDress)
        Pinions->SetRelativeRotation(FRotator(-Sway,.34f*Bank,Bank+94.f*Brace));
    else
    {
        // The new fan unfolds along +Y in its authoring frame. The imported
        // torso looks down -Y, so turn the fan back about its own shoulder
        // pivot. Ease it up on landing without crossing the two-hand axe.
        const FQuat Sweep=FRotator(-Sway,.34f*Bank,Bank-12.f*Brace).Quaternion();
        Pinions->SetRelativeRotation(Sweep*FQuat(FVector::UpVector,UE_PI));
    }
    float Values[5]={.111f+.058f*Beat+.44f*Surge,0,0,
        .095f+.125f*Input.Pace+.049f*std::sin(Flutter*.61f)+Tuck,Input.Fall};
    if(T>=0)
    {
        struct Fold{float At;float Values[4];};
        static constexpr Fold Poses[]={
            {0,{.15f,0,0,.1f}},{.148f,{.38f,.09f,0,.12f}},{.32f,{.15f,.85f,0,0}},
            {.442f,{.81f,.16f,.03f,0}},{.58f,{.04f,0,.96f,0}},
            {.806f,{.79f,.12f,.09f,0}},{1.103f,{.31f,.68f,0,0}},
            {1.331f,{.64f,.03f,.33f,0}},{1.485f,{.31f,0,.69f,0}},{1.725f,{.87f,.13f,0,0}},
            // Contract at the apex, flare to brake, then sweep up to let
            // the landing read through the gap between the wingtips.
            {1.928f,{.82f,.09f,0,.09f}},{2.146f,{.37f,.16f,0,.47f}},
            {2.331f,{.27f,.31f,0,.42f}},{2.482f,{.19f,.72f,0,.09f}},
            {2.552f,{.64f,.36f,0,0}},{2.613f,{.55f,.45f,0,0}},
            {2.767f,{0,.57f,0,.43f}},{2.896f,{.02f,.46f,0,.52f}},
            {3.067f,{.24f,.56f,0,.2f}},{3.276f,{.55f,.166f,0,.284f}},
            {3.498f,{.16f,.065f,0,.34f}},{3.736f,{.11f,0,0,.11f}}};
        int Next=1;while(Next+1<int(UE_ARRAY_COUNT(Poses))&&T>Poses[Next].At)++Next;
        float Blend=Ease(Poses[Next-1].At,Poses[Next].At,T);
        for(int I=0;I<4;++I)Values[I]=Demi::Mix(Poses[Next-1].Values[I],Poses[Next].Values[I],Blend);
    }
    for(int I=0;I<5;++I)if(!Feather[I].IsNone())Pinions->SetMorphTarget(Feather[I],Values[I]*(I==4?1.f:1.f-Input.Fall));
    if(!Library->FieldDress)
    {
        const float Catch=T<0?0.f:Ease(2.56f,2.675f,T)*(1-Ease(2.68f,3.37f,T));
        const float Billow=(1-Input.Fall)*Depth*(.181f+.19f*Input.Pace+.248f*Air+.423f*Catch);
        for(int J=0;J<2;++J)
        {
            const float CycleAge=Flutter*1.129f+J*1.39f;
            float Shift=.53f+.32f*std::sin(CycleAge)+.15f*std::sin(CycleAge*1.77f);
            Pinions->SetMorphTarget(Feather[5+J],Shift*Billow);
        }
    }
}
void ADEPerformer::Perform(const FDEPerformance& Input)
{
    if(!Awake)return;
    FDEMotionPacket Packet=Input.Body;
    const auto& Root=Packet.Root;
    SetActorLocationAndRotation(Cm(Root.pos),Facing(Root.dir),false,nullptr,ETeleportType::TeleportPhysics);
    if(FMath::Abs(GetActorScale3D().X-Root.size)>.00001)SetActorScale3D(FVector(Root.size));
    if(Persona!=EDEFigure::Greywatch)
    {
        const bool Axe=Persona==EDEFigure::Warden;
        if(Axe&&Packet.King!=WasKing)
        {
            WasKing=Packet.King;
            Prop->SetStaticMesh(Library->Weapons[WasKing?2:1]);
            if(Library->Ascendant)
            {
                // Both garments share the exact source rig. Keep the current
                // animation state and weapon frame during the scale change.
                USkeletalMesh* Fitting=WasKing?Library->Ascendant.Get():Library->Skins[1].Get();
                Body->SetSkeletalMesh(Fitting,false);
                NeedsFirstPose=true;
            }
        }
        Grasp=Input.Grip;
        const FQuat Rotation=FrameRotation(Grasp);
        if(!Input.Drop)
        {
            // Keep the forward edge of each axe on the same calibrated strike track.
            double Length=Axe?(119.6/(Packet.King?119.61778:120.96227)):1.;
            Prop->SetRelativeTransform(FTransform(Rotation,Cm(Grasp.center),FVector(Length,Axe&&!Packet.King?1.28:1.,1)));
        }
        else Prop->SetWorldTransform(Input.FallenWeapon);
        Packet.Shape=true;
        auto& S=Packet.Shaft;
        S.Axe=Axe;S.Alpha=Input.GripAlpha;S.Support=Grasp.grip;
        S.Center=Grasp.palm();S.Direction=Grasp.forward;S.Gap=Axe?Grasp.axeSpan:.191f;S.Side=Grasp.side;S.Roll=Grasp.roll;
        if(Axe)Wings(Input);
        else
        {
            if(Input.RecordedFace)
            {
                Expression=*Input.RecordedFace;
                Listen(0,Input.Face);
            }
            else
            {
                if(Packet.CutToPose)Expression={};
                Listen(Packet.CutToPose?FMath::Max(Packet.Delta,.033f):Packet.Delta,Input.Face);
            }
            if(!Forelock[0].IsNone())
            {
                // Hair follows the acceleration of the turn and rises as the
                // cloth catches the air. Nothing here moves the jaw or weapon.
                const float Elapsed=Packet.Elapsed,Delta=FMath::Clamp(Packet.Delta,0.f,.069f);
                float Drag=Delta>.0001f?FMath::Clamp(Packet.Turn/Delta,-9.f,9.f):0.f;
                const float Air=Demi::Sat(-Packet.GroundLevel);
                const FVector2D Goal(-.102f*Drag+.098f*std::sin(3.71f*Elapsed),
                    Demi::Sat(.082f+.503f*Input.Pace+.31f*Air+.26f*Packet.Response+.071f*std::cos(4.53f*Elapsed)));
                if(Packet.CutToPose||NeedsFirstPose){HairOffset=Goal;HairRate=FVector2D::ZeroVector;}
                else
                {
                    const int Steps=FMath::Max(1,FMath::CeilToInt(Delta*90.f));
                    const double Time=Delta/Steps;
                    for(int I=0;I<Steps;++I)
                    {
                        HairRate+=((Goal-HairOffset)*237.-HairRate*16.7)*Time;
                        HairOffset+=HairRate*Time;
                    }
                }
                Body->SetMorphTarget(Forelock[0],Demi::Sat(float(-HairOffset.X)));
                Body->SetMorphTarget(Forelock[1],Demi::Sat(float(HairOffset.X)));
                Body->SetMorphTarget(Forelock[2],Demi::Sat(float(HairOffset.Y)));
            }
            int Channel=0;
            Packet.EmitFace=true;
            Expression.sendControls([&](const char*,float Value)
            {
                if(Channel>=FDEMotionPacket::FaceCount)return;
                Packet.NameOfControl[Channel]=FacialChannels[Channel];
                Packet.Control[Channel++]=Value;
            });
        }
        // The same named digital flexion curves are present on both
        // Warden bodies. Let the leading glove relax on every release.
        if(!Fingers[0].IsNone())Body->SetMorphTarget(Fingers[0],Grasp.grip*Input.GripAlpha);
        if(!Fingers[1].IsNone())Body->SetMorphTarget(Fingers[1],Input.GripAlpha);
    }
    if(auto* Animation=Cast<UDEMotionInstance>(Body->GetAnimInstance()))
    {
        // Wake can run after the scheduler has collected this group's skeletal ticks.
        // Resolve the first pose now so the body and weapon appear in the same frame.
        // A second evaluation on this frame is idempotent (cut and no elapsed time).
        if(NeedsFirstPose){Packet.CutToPose=true;Packet.Delta=0;}
        Animation->Submit(Packet);
        if(NeedsFirstPose)
        {
            Body->TickAnimation(0.f,false);
            Body->RefreshBoneTransforms(nullptr);
            Body->ClearMotionVector();
            NeedsFirstPose=false;
        }
    }
}
FVector ADEPerformer::Palm(bool Main)const
{
    auto T=Body->GetSocketTransform(Main?TEXT("Gauntlet_R"):TEXT("Gauntlet_L"));
    return T.TransformPosition(FVector(Main?-.6:.6,-1.8,-9.8));
}
FVector ADEPerformer::GripWorld(bool Main)const
{
    return GetActorTransform().TransformPosition(Cm(Main?Grasp.palm():Grasp.pommel(Persona==EDEFigure::Warden)));
}
FVector ADEPerformer::Marker(FName Bone)const{return Body->GetSocketLocation(Bone);}
void ADEPerformer::LogFit(const FString& Label)const
{
    if(Persona==EDEFigure::Greywatch)
    {
        UE_LOG(LogTemp,Display,TEXT("DMLAB shot %s fang %s breast %s"),*Label,*Marker(TEXT("Fang")).ToString(),*Marker(TEXT("Breast")).ToString());
        return;
    }
    UE_LOG(LogTemp,Display,TEXT("DMLAB shot %s palms %.2f / %.2f mm, helm %s, blade %s"),*Label,
        10*FVector::Dist(Palm(true),GripWorld(true)),10*FVector::Dist(Palm(false),GripWorld(false)),
        *Marker(TEXT("Helm")).ToString(),*Prop->GetComponentLocation().ToString());
}
