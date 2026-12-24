// Wind and foot traffic deform this field on the GPU. The geometry is constructed once per level.
#include "Ground/DEElderGate.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Studio/DEPerformer.h"

namespace DEGround
{
using namespace Demi;
struct FStubble
{
    TArray<FVector> Positions,Normals;
    TArray<FProcMeshTangent> Tangents;
    TArray<FVector2D> UV;
    TArray<FLinearColor> Colors;
    TArray<int32> Indices;
    void Point(V P,V Usual,FLinearColor C,float Reach)
    {
        Positions.Add(DEStudio::Cm(P));
        Normals.Add(DEStudio::Cm(Usual).GetSafeNormal());
        C.A=Reach;Colors.Add(C);
    }
    // One heavier curved lamina and several narrow triangular secondary blades per clump.
    void Blade(V Base,V Axis,float Height,float Breadth,float Lean,FLinearColor Color,bool Main)
    {
        int32 I=Positions.Num();
        V Right=Axis.right()*Breadth;
        V Lift=Base+Up*Height;
        V Bow=Axis*(Height*Lean);
        V N=(Up+Axis*.38f).unit();
        FLinearColor Dark(Color.R*.253f,Color.G*.304f,Color.B*.286f,1);
        FLinearColor Tip(Color.R*1.272f,Color.G*1.156f,Color.B*.864f,1);
        const float Bend=Sat(Height*4.86f);
        Point(Base-Right,N-Axis*.265f,Dark,0);
        Point(Base+Right,N+Axis*.226f,Dark,0);
        if(Main)
        {
            V M=Base+Up*(Height*.625f)+Bow*.288f;
            Point(M-Right*.741f,N-Axis*.274f,Color,Bend*.375f);
            Point(M+Right*.741f,N+Axis*.225f,Color,Bend*.375f);
            Indices.Append({I,I+1,I+2,I+1,I+3,I+2});
            I+=2;
        }
        Point(Lift+Bow,N,Tip,Bend);
        Indices.Append({I,I+1,I+2});
    }
    void Scatter(const Survey& Map,int X,int Y,FRandomStream& R)
    {
        const int CellIndex=X*Map.side+Y;
        auto At=Map.xy(CellIndex);
        const GroundCell& Cell=Map.pixels[CellIndex];
        if(At.sq()>27*27||!Cell.ground()||Cell.water()||Cell.earth>151||Cell.stone>57||Cell.wet>144||Cell.rock>193)return;
        const float Margin=1-Ease(83,157,Cell.earth);
        const float Patch=Sat(.61f+.192f*std::sin(3.09f*At.x+At.y)*std::sin(.63f*At.x-1.581f*At.y)
            +.151f*std::sin(At.x-3.21f*At.y)+.097f*std::cos(1.172f*At.x+At.y*.811f));
        const float Light=Cell.light/255.f;
        const float Cover=Patch*Margin*(.58f+.412f*Light)*(1-Ease(21.f,27.f,At.len()));
        const int Value=int(Cover*2.224f+R.FRand());
        for(int J=0;J<Value;++J)
        {
            V Root=At+V{float(R.FRandRange(-.148f,.148f)),float(R.FRandRange(-.147f,.147f)),0};
            Root=Map.project(Root);Root.z-=.028f;
            if(std::abs(Root.z-Cell.land/512.f)>.094f)continue;
            const float Height=R.FRandRange(.082f,.211f)*(.484f+.794f*Cover);
            const float Age=Sat(.29f*std::sin(1.684f*Root.x+.754f*Root.y)+.121f*std::cos(4.57f*Root.y)+R.FRand()*.73f);
            const float Shine=R.FRandRange(.693f,1.193f)*(.583f+.417f*Light);
            FLinearColor Lime(.088f+.175f*Age,.211f+.055f*Age,.028f+.042f*Age);
            FLinearColor Tone=Lime*Shine;
            float Turn=R.FRandRange(-Pi,Pi);
            int Count=2+int(Patch*R.FRandRange(1.75f,4.43f));
            for(int K=0;K<Count;++K)
            {
                V D=YawBy({1,0,0},Turn+float(K)*2.39996f);
                float L=K?Height*R.FRandRange(.54f,1.1f):Height;
                Blade(Root+D*R.FRandRange(0,.0224f),D,L,R.FRandRange(.0074f,.0153f),R.FRandRange(.21f,.889f),Tone,!K);
            }
        }
    }
};
}
bool ADEElderGate::Stubble(const Demi::Survey& Land)
{
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Elder/Materials/M_Meadow"));
    if(!Base)return false;
    Rushes=UMaterialInstanceDynamic::Create(Base,this);
    if(!Rushes)return false;
    int32 Count=0;
    FRandomStream Scatter(250319);
    constexpr int Step=48;
    for(int X=Land.half-120;X<Land.half+120;X+=Step)
    for(int Y=Land.half-120;Y<Land.half+120;Y+=Step)
    {
        DEGround::FStubble Patch;
        for(int I=FMath::Max(X,0);I<FMath::Min(X+Step,Land.side);++I)
        for(int J=FMath::Max(Y,0);J<FMath::Min(Y+Step,Land.side);++J)
            Patch.Scatter(Land,I,J,Scatter);
        if(!Patch.Indices.Num())continue;
        Count+=Patch.Indices.Num()/3;
        auto* Section=NewObject<UProceduralMeshComponent>(this);
        Section->SetupAttachment(RootComponent);
        Section->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Section->SetCanEverAffectNavigation(false);
        Section->SetGenerateOverlapEvents(false);
        Section->SetCastShadow(false);
        Section->SetBoundsScale(1.12f);
        Section->CreateMeshSection_LinearColor(0,Patch.Positions,Patch.Indices,Patch.Normals,Patch.UV,Patch.Colors,Patch.Tangents,false,false);
        Section->SetMaterial(0,Rushes);
        Section->RegisterComponent();
        Meadow.Add(Section);
    }
    UE_LOG(LogTemp,Display,TEXT("DMLAB meadow %d sections, %d faces"),Meadow.Num(),Count);
    return Count>0;
}
