#include "Ground/DEElderGate.h"
#include "ProceduralMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Studio/DEPerformer.h"
#include "Studio/LightRig.h"
namespace DEGround
{
using namespace DEStudio;
struct FTile
{
    TArray<FVector> Points,Normal;
    TArray<FProcMeshTangent> Tangent;
    TArray<FVector2D> UV;
    TArray<FLinearColor> Color;
    TArray<int32> Indices;
    void Reserve(int Capacity)
    {
        Points.Reserve(Capacity);Normal.Reserve(Capacity);Tangent.Reserve(Capacity);UV.Reserve(Capacity);
        Color.Reserve(Capacity);Indices.Reserve(6*Capacity);
    }
    void Put(Demi::V Location,FVector Up,FLinearColor Hue,float Scale)
    {
        Points.Add(Cm(Location));
        Normal.Add(Up);
        Tangent.Emplace(FVector::VectorPlaneProject(FVector::ForwardVector,Up).GetSafeNormal(),false);
        UV.Emplace(Scale*Location.x,Scale*Location.y);
        Color.Add(Hue);
    }
};
static int Tier(const std::string& Type)
{
    if(Type=="turf"||Type=="wildgrass"||Type=="shingle"||Type=="debris"||Type=="sedge"||Type=="daisy"||
       Type=="honeygrass"||Type=="gold"||Type=="buttercup"||Type=="speedwell")return 3;
    if(Type=="fescue"||Type=="foxglove"||Type=="lupin"||Type=="fern"||Type=="iris"||Type=="berries"||
       Type=="reeds"||Type=="ceps"||Type=="herbs"||Type=="gooseberry")return 2;
    if(Type=="oak"||Type=="lime"||Type=="ash"||Type=="patriarch"||Type=="willow"||
       Type=="elder_gate"||Type=="hollow_log")return 0;
    return 1;
}
}
ADEElderGate::ADEElderGate()
{
    PrimaryActorTick.bCanEverTick=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Glade")));
}
bool ADEElderGate::Earth(const Demi::Survey& Land,int Row,int Col,int Span,bool Water,UMaterialInterface* Surface)
{
    using namespace DEGround;
    using Demi::Sat;
    const int Size=Land.side;
    FTile Tile;
    const int Width=FMath::Min(Span,Size-1-Col),Height=FMath::Min(Span,Size-1-Row);
    if(Height<=0||Width<=0)return true;
    // Build the current field once. Only stones actually crossing the river
    // surface disturb it. No per-frame overlap, reflection capture or simulation.
    struct FEddy{Demi::V Center;float Radius;};
    TArray<FEddy> Rocks;
    if(Water)
    {
        auto A=Land.xy(Row*Size+Col),B=Land.xy((Row+Height)*Size+Col+Width);
        for(const auto& Stand:Land.grove)
        {
            if(Stand.tree.rfind("scree",0)!=0&&Stand.tree.rfind("ledge",0)!=0)continue;
            for(const auto& Stone:Stand.instances)
            {
                auto Q=Stone.position;
                if(Q.x<A.x-2||Q.x>B.x+2||Q.y<A.y-2||Q.y>B.y+2)continue;
                const auto& Cell=Land.get(Q);
                if(!Cell.water()||std::abs(Q.z-Cell.river/512.f)>Stone.scale.z*.53f)continue;
                Rocks.Add({Q,(Stone.scale.x+Stone.scale.y)*.217f});
            }
        }
    }
    const int Stride=Width+1;
    Tile.Reserve((Width+1)*(Height+1));
    auto at=[&](int X,int Y)->const Demi::GroundCell&{
        return Land.pixels[FMath::Clamp(X,0,Size-1)*Size+FMath::Clamp(Y,0,Size-1)];
    };
    TArray<int32> Remap;
    Remap.Init(-1,(Width+1)*(Height+1));
    for(int X=Row;X<=Row+Height;++X)for(int Y=Col;Y<=Col+Width;++Y)
    {
        const auto& Cell=at(X,Y);
        if(Water&&!Cell.water())continue;
        Remap[(X-Row)*Stride+Y-Col]=Tile.Points.Num();
        auto Location=Land.xy(X*Size+Y);
        if(Water)
        {
            Location.z=Cell.river/512.f;
            const float Depth=Sat((Cell.river-Cell.land)/612.f);
            auto Fall=[&](const Demi::GroundCell& Next){
                return Next.water()?float(Cell.river-Next.river):0.f;
            };
            const float Flow=FMath::Abs(Fall(at(X-1,Y))-Fall(at(X+1,Y)))/256.f;
            const float Bank=Sat(1.25f-2.7f*Depth);
            const float Rift=.56f+.27f*std::cos(Location.x*2.21f+Location.y*1.71f)
                +.17f*std::cos(Location.x*.8f-Location.y*4.f);
            const float Rapid=Sat(Flow*8.f+.38f*Bank)*(.21f+.79f*Rift);
            float Wake=0;
            for(const auto& Rock:Rocks)
            {
                auto D=Location-Rock.Center;
                float SpanX=Rock.Radius+.109f;
                if(std::abs(D.y)>SpanX+.38f||std::abs(D.x)>SpanX+1.16f)continue;
                float Foil=1-Demi::Ease(SpanX-.069f,SpanX+.22f,D.flat().len());
                float Tail=Demi::Ease(0,.261f,-D.x)*(1-Demi::Ease(SpanX+.06f,SpanX+1.16f,-D.x));
                float Broken=1-Demi::Ease(0,SpanX+.197f,std::abs(D.y+.059f*std::cos(D.x*11)));
                Wake=FMath::Max(Wake,FMath::Max(Foil,.78f*Broken*Tail));
            }
            Tile.Put(Location,FVector::UpVector,FLinearColor(Depth,Cell.light/255.f,Sat(Rapid+.47f*Wake),Wake),.216f);
        }
        else
        {
            Location.z=Cell.land/512.f;
            // Two quarter-metre steps span half a metre, or 256 height units.
            const auto N=FVector(at(X-1,Y).land-at(X+1,Y).land,at(X,Y-1).land-at(X,Y+1).land,256.).GetSafeNormal();
            FLinearColor Color(Sat(Cell.earth/232.f),Sat(Cell.stone/255.f),Sat(Cell.wet/255.f),
                .134f+.866f*Cell.light/255.f);
            Tile.Put(Location,N,Color,1.f);
        }
    }
    for(int X=0;X<Height;++X)for(int Y=0;Y<Width;++Y)
    {
        int I=X*Stride+Y;
        int A=Remap[I],B=Remap[I+1],C=Remap[I+Stride],D=Remap[I+Stride+1];
        if(B>=0&&C>=0)
        {
            if(A>=0)Tile.Indices.Append({A,B,C});
            if(D>=0)Tile.Indices.Append({B,D,C});
        }
        else if(A>=0&&D>=0)
        {
            if(B>=0)Tile.Indices.Append({A,B,D});
            if(C>=0)Tile.Indices.Append({A,D,C});
        }
    }
    if(Tile.Indices.IsEmpty())return true;
    auto* Section=NewObject<UProceduralMeshComponent>(this);
    Section->SetupAttachment(RootComponent);
    Section->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Section->SetCanEverAffectNavigation(false);
    Section->SetGenerateOverlapEvents(false);
    Section->SetCastShadow(!Water);
    Section->CreateMeshSection_LinearColor(0,Tile.Points,Tile.Indices,Tile.Normal,Tile.UV,Tile.Color,Tile.Tangent,false,false);
    Section->SetMaterial(0,Surface);
    Section->RegisterComponent();
    (Water?Streams:Soil).Add(Section);
    return true;
}
bool ADEElderGate::Plant(const Demi::Survey& Land,const Demi::Stand& Group)
{
    using namespace DEStudio;
    const int ClassIndex=DEGround::Tier(Group.tree);
    const FString Label=UTF8_TO_TCHAR(Group.tree.c_str());
    const FString MeshPath=TEXT("/Game/Elder/Grove/SM_")+Label;
    UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*MeshPath);
    if(!Mesh)return false;
    auto* Instances=NewObject<UHierarchicalInstancedStaticMeshComponent>(this,FName(*(TEXT("Grove_")+Label)));
    Instances->SetupAttachment(RootComponent);
    Instances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Instances->SetCanEverAffectNavigation(false);
    Instances->SetGenerateOverlapEvents(false);
    Instances->SetStaticMesh(Mesh);
    Instances->SetMobility(EComponentMobility::Movable);
    if(ClassIndex==0)
    {
        for(int K=0;K<Instances->GetNumMaterials();++K)
        {
            auto* Cover=Instances->CreateDynamicMaterialInstance(K);
            if(Cover)Canopy.Add(Cover);
        }
    }
    TArray<FTransform> Transforms;Transforms.Reserve(int32(Group.instances.size()));
    for(auto& Place:Group.instances)
    {
        FQuat Rot=FRotator(0,Place.yaw,0).Quaternion();
        if(Place.slope>.001f)
        {
            const FVector Up=Cm(Land.normal(Place.position)).GetSafeNormal();
            const auto Bend=FQuat::FindBetweenNormals(FVector::UpVector,Up);
            Rot=FQuat::Slerp(FQuat::Identity,Bend,double(Place.slope))*Rot;
        }
        Transforms.Emplace(Rot,Cm(Place.position),FVector(Place.scale.x,Place.scale.y,Place.scale.z));
    }
    Instances->AddInstances(Transforms,false,false,false);
    Instances->RegisterComponent();
    if(Group.tree=="lamp")
    {
        const bool Evening=DEStudio::FDaylight::Selected()==DEStudio::FDaylight::EHour::BlueHour;
        for(const FTransform& T:Transforms)
        {
            auto* Lantern=NewObject<UPointLightComponent>(this);
            Lantern->SetupAttachment(RootComponent);
            Lantern->SetMobility(EComponentMobility::Movable);
            Lantern->SetRelativeLocation(T.TransformPosition(FVector(0,0,133)));
            Lantern->SetCastShadows(false);
            Lantern->SetAffectTranslucentLighting(false);
            Lantern->bUseInverseSquaredFalloff=false;
            Lantern->SetLightFalloffExponent(Evening?2.31f:2.74f);
            Lantern->SetLightColor(Evening?FLinearColor(1.f,.349f,.081f):FLinearColor(1.f,.428f,.099f));
            Lantern->SetIntensity(Evening?7.6f:3.3f);
            Lantern->SetAttenuationRadius(Evening?344.f:201.f);
            Lantern->RegisterComponent();
        }
    }
    Plants.Add(Instances);Density.Add(ClassIndex);
    return Instances->GetInstanceCount()==Transforms.Num();
}
void ADEElderGate::Features(bool Trees,bool Banks)
{
    for(auto& P:Plants)P->SetVisibility(Trees);
    for(auto& P:Meadow)P->SetVisibility(Trees);
    for(auto& W:Streams)W->SetVisibility(Banks);
}
// The portrait lens can see beyond the playable grid on a low orbit.
// Knit the exact edge samples into a distant, tree-lined ridge. This has no collision,
// creates no new walkable cells and never submits a draw in the combat camera.
bool ADEElderGate::TreeLine(const Demi::Survey& Land,UMaterialInterface* SoilShader)
{
    using namespace DEGround;
    using namespace DEStudio;
    using Demi::V;
    FTile Tile;
    constexpr int Bands=28;
    const int Count=Land.side;
    const float Edge=Land.half*Land.cell;
    Tile.Reserve(Count*(Bands+1)*4);
    auto Shape=[&](V Outer,V Inner,float Distance)
    {
        const float Low=Land.get(Inner).land/512.f;
        const float Ridge=9.6f+2.9f*std::sin(Outer.x*.124f+Outer.y*.207f)+
            2.7f*std::sin(Outer.x*.263f-Outer.y*.173f)+.62f*std::cos(Outer.x*.63f+Outer.y*.63f);
        return Low*(1.f-.71f*Demi::Ease(.5f,13.f,Distance))+
            Ridge*Demi::Ease(.25f,24.f,Distance)+18.6f*Demi::Ease(22.f,42.f,Distance);
    };
    const V Bases[]={{1,0,0},{0,1,0},{-1,0,0},{0,-1,0}};
    TArray<FTransform> Trees,Shrubs;
    auto Seed=[](int N){return float((uint32(N)*1731274783u+uint32(N)*uint32(N)*303573411u+349071319u)%19031u)/19031.f;};
    int Id=86;
    for(const V Out:Bases)
    {
        const int Base=Tile.Points.Num();
        const V Along=Out.right();
        for(int J=0;J<=Bands;++J)
        {
            const float Radius=J*1.5f;
            for(int I=0;I<Count;++I)
            {
                const V In=Out*Edge+Along*((I-Land.half)*Land.cell);
                V Site=In*(1.f+Radius/Edge);
                Site.z=Shape(Site,In,Radius);
                const auto& Pixel=Land.pixels[Land.index(In)];
                const V Normal=J? (Demi::Up-Out*(.46f+.26f*std::sin(Site.x*.42f-Site.y*.223f))).unit():Land.normal(In);
                const float Shade=J?.326f+.158f*std::sin(Site.x*.82f+Site.y*.724f):.134f+.866f*Pixel.light/255.f;
                const float SoilMix=J?.067f:Demi::Sat(Pixel.earth/232.f);
                Tile.Put(Site,FVector(Normal.x,Normal.y,Normal.z),FLinearColor(SoilMix,J?0:Pixel.stone/255.f,
                    J?0:Pixel.wet/255.f,Shade),1.f);
                if(I+1<Count&&J<Bands)
                {
                    int K=Base+J*Count+I;
                    Tile.Indices.Append({K,K+1,K+Count,K+1,K+Count+1,K+Count});
                }
            }
        }
        for(int Row=0;Row<4;++Row)
        {
            const bool Low=(Row&1)==0;
            const int Groups=Low?27:15;
            for(int J=0;J<Groups;++J,Id+=5)
            {
                const float Depth=1.42f+3.21f*Seed(Id)+Row*5.15f;
                const V Inner=Out*Edge+Along*(Edge*((J+.14f+.72f*Seed(Id+1))*2.f/Groups-1.f));
                V Site=Inner*(1+Depth/Edge);
                Site.z=Shape(Site,Inner,Depth)-(Low?.41f:.69f);
                const float Scale=Low?1.81f+1.21f*Seed(Id+2):1.26f+.982f*Seed(Id+2);
                auto& Grove=Low?Shrubs:Trees;
                Grove.Emplace(FRotator(0,Seed(Id+4)*360,0).Quaternion(),Cm(Site),
                    FVector(Scale,Scale*(.81f+.34f*Seed(Id+3)),Scale*(1.04f+.44f*Seed(Id))));
            }
        }
    }
    auto* Skirt=NewObject<UProceduralMeshComponent>(this,TEXT("ValleyRim"));
    auto PrepareSection=[&](UPrimitiveComponent* Part)
    {
        Part->SetupAttachment(RootComponent);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCastShadow(false);
        Part->SetVisibility(false);
        Horizon.Add(Part);
    };
    PrepareSection(Skirt);
    Skirt->CreateMeshSection_LinearColor(0,Tile.Points,Tile.Indices,Tile.Normal,Tile.UV,Tile.Color,Tile.Tangent,false,false);
    Skirt->SetMaterial(0,SoilShader);Skirt->RegisterComponent();
    auto Fill=[&](const TCHAR* MeshName,const TCHAR* Label,const TArray<FTransform>& Places)
    {
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,MeshName);
        if(!Mesh)return false;
        auto* Part=NewObject<UHierarchicalInstancedStaticMeshComponent>(this,FName(Label));
        PrepareSection(Part);
        Part->SetStaticMesh(Mesh);
        Part->AddInstances(Places,false,false,false);
        Part->RegisterComponent();
        return true;
    };
    return Fill(TEXT("/Game/Elder/Grove/SM_lime"),TEXT("OuterBoughs"),Trees)&&
        Fill(TEXT("/Game/Elder/Grove/SM_alder"),TEXT("OuterBrake"),Shrubs);
}
void ADEElderGate::DistantView(bool Open)
{
    for(auto& Part:Horizon)Part->SetVisibility(Open);
}
void ADEElderGate::Profile(int32 Choice)
{
    Choice=FMath::Clamp(Choice,0,2);
    for(auto& P:Meadow)P->SetVisibility(Choice>0);
    // Distances measured to the lens, which sits 42 m away in the close and standard compositions.
    static constexpr int32 End[3][4]={{7700,6520,5580,5100},{8450,7230,6410,5770},{9260,8450,7290,6750}};
    for(int I=0;I<Plants.Num();++I)
    {
        const int D=Density[I];
        const int Far=End[Choice][D];
        Plants[I]->SetCullDistances(Far-530,Far);
        Plants[I]->SetCastShadow(D<=Choice+1);
    }
}
bool ADEElderGate::Sow(const Demi::Survey& Land)
{
    auto* EarthLayer=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Elder/Materials/M_ElderSoil"));
    auto* Creek=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Elder/Materials/M_Water"));
    if(!EarthLayer||!Creek||Land.side<=1)return false;
    constexpr int Span=88;
    for(int R=0;R<Land.side-1;R+=Span)for(int C=0;C<Land.side-1;C+=Span)
    {
        if(!Earth(Land,R,C,Span,false,EarthLayer)||!Earth(Land,R,C,Span,true,Creek))return false;
    }
    if(!Stubble(Land)||!TreeLine(Land,EarthLayer))return false;
    int Count=0;
    for(const auto& Group:Land.grove)
    {
        if(!Plant(Land,Group))return false;
        Count+=int(Group.instances.size());
    }
    UE_LOG(LogTemp,Display,TEXT("DMLAB survey %d tiles, %d streams, %d plants and landmarks in %d stands"),
        Soil.Num(),Streams.Num(),Count,Plants.Num());
    Profile(1);
    return true;
}
void ADEElderGate::Sightline(Demi::V Follow,Demi::V Rival,bool Nearby,float Delta,float Time)
{
    auto Vector=[](Demi::V P){return FLinearColor(100*P.x,100*P.y,100*P.z,1);};
    const auto P=Vector(Follow);
    const auto E=Nearby?Vector(Rival):P;
    static const FName Focus(TEXT("Follow")),Other(TEXT("Rival"));
    if(Rushes)
    {
        Loiter=Delta<=0||(Follow-Loiter).sq()>9?Follow:Demi::Mix(Loiter,Follow,1-std::exp(-Delta*5.5f));
        Rushes->SetVectorParameterValue(Focus,P);
        Rushes->SetVectorParameterValue(Other,Nearby?E:FLinearColor(0,0,-10000,1));
        Rushes->SetVectorParameterValue(TEXT("Wake"),Vector(Loiter));
        Rushes->SetScalarParameterValue(TEXT("WindTime"),Time);
    }
    for(auto& Material:Canopy)
    {
        Material->SetVectorParameterValue(Focus,P);
        Material->SetVectorParameterValue(Other,E);
    }
}
