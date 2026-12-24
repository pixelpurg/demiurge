#include "Studio/DELightPaint.h"
#include "Studio/DEPerformer.h"
#include "Motion/Tread.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace DEPaint
{
using DEStudio::Cm;
using DEStudio::Meters;
void FView::Align(FVector Location,FRotator Rotation,float Clock)
{
    const FQuat Q=Rotation.Quaternion();
    right=Meters(Q.GetAxisY()*100.);
    up=Meters(Q.GetAxisZ()*100.);
    toEye=Meters(Q.GetAxisX()*-100.);
    eye=Meters(Location);time=Clock;
}
FVector2D FSheet::Cell(int Index,float U,float W)
{
    // A half-texel is insufficient for trilinear samples at the far zoom.
    constexpr double Inset=.025;
    double X=Inset+(1-2*Inset)*Demi::Sat(U),Y=Inset+(1-2*Inset)*Demi::Sat(W);
    return FVector2D(((Index&7)+X)*.125,((Index>>3)+Y)*.125);
}
void FSheet::Grow(int Target)
{
    int Size=FMath::Max(256,int(FMath::RoundUpToPowerOfTwo(uint32(Target))));
    Vertices.SetNumZeroed(Size);
    Paint.SetNumZeroed(Size);
    UV.SetNumZeroed(Size);
    if(Lit)
    {
        Normals.SetNumZeroed(Size);
        Tangents.SetNum(Size);
    }
}
void FSheet::Quad(V A,V B,V C,V D,Tint CA,Tint CB,Tint CC,Tint CD,int Tile,float Start,float Finish)
{
    if(Used>131068||CA.A+CB.A+CC.A+CD.A<.002f)return;
    if(Used+4>Vertices.Num())Grow(Used+4);
    int At=Used;Used+=4;
    Vertices[At]=Cm(A);Vertices[At+1]=Cm(B);Vertices[At+2]=Cm(C);Vertices[At+3]=Cm(D);
    Paint[At]=CA;Paint[At+1]=CB;Paint[At+2]=CC;Paint[At+3]=CD;
    if(Textured)
    {
        UV[At]=Cell(Tile,Start,0);UV[At+1]=Cell(Tile,Finish,0);
        UV[At+2]=Cell(Tile,Finish,1);UV[At+3]=Cell(Tile,Start,1);
    }
    if(Lit)
    {
        V Normal=(B-A).cross(C-A).unit();
        if(Normal.dot(Camera.toEye)<0)Normal=-Normal;
        FVector N=Cm(Normal).GetSafeNormal();
        FVector T=Cm(B-A).GetSafeNormal();
        for(int I=0;I<4;++I){Normals[At+I]=N;Tangents[At+I]=FProcMeshTangent(T,false);}
    }
}
void FSheet::Brush(V Origin,V Right,V Up,Tint Color,int Tile)
{
    Quad(Origin-Right+Up,Origin+Right+Up,Origin+Right-Up,Origin-Right-Up,Color,Color,Color,Color,Tile);
}
void FSheet::Flare(V Origin,float Radius,Tint Color,int Tile,float Turn,float Aspect)
{
    if(Radius<.0001f||Color.A<=.002f)return;
    V Right=(Camera.right*std::cos(Turn)+Camera.up*std::sin(Turn))*Radius;
    V Up=(Camera.up*std::cos(Turn)-Camera.right*std::sin(Turn))*(Radius*Aspect);
    Brush(Origin,Right,Up,Color,Tile);
}
void FSheet::Strip(V A,V B,float R1,float R2,Tint First,Tint Last,int Tile)
{
    V Width=Camera.toEye.cross(B-A).unit();
    if(Width.sq()<.001f)return;
    Quad(A+Width*R1,B+Width*R2,B-Width*R2,A-Width*R1,First,Last,Last,First,Tile);
}
void FSheet::Arc(V Center,float Radius,float HalfWidth,float Start,float Finish,Tint Inner,Tint Outer,int Parts)
{
    if(Radius<0||HalfWidth<=0||Parts<2)return;
    V From=Demi::Face(Start);
    float Near=(std::max)(.0001f,Radius-HalfWidth);
    for(int I=1;I<=Parts;++I)
    {
        V To=Demi::Face(Demi::Mix(Start,Finish,float(I)/Parts));
        Quad(Center+From*Near,Center+To*Near,Center+To*(Radius+HalfWidth),Center+From*(Radius+HalfWidth),Inner,Inner,Outer,Outer);
        From=To;
    }
}
void FSheet::Facet(V P,V Along,V Side,float Boost,Tint Color)
{
    V Roof=Along.cross(Side).unit()*Boost;
    V A=P-Along,B=P+Side,C=P+Along,D=P-Side;
    Quad(A,B,P+Roof,P+Roof,Color,Color,Color,Color);
    Quad(B,C,P+Roof,P+Roof,Color,Color,Color,Color);
    Quad(C,D,P+Roof,P+Roof,Color,Color,Color,Color);
    Quad(D,A,P+Roof,P+Roof,Color,Color,Color,Color);
}
void FSheet::End()
{
    if(!Mesh)return;
    if(!Used)
    {
        if(Mesh->IsVisible())Mesh->SetVisibility(false);
        return;
    }
    if(!Mesh->IsVisible())Mesh->SetVisibility(true);
    for(int I=Used;I<Vertices.Num();++I)
    {
        Vertices[I]=Vertices[0];Paint[I]=Tint::Transparent;
    }
    if(Capacity!=Vertices.Num())
    {
        Capacity=Vertices.Num();
        TArray<int32> Faces;Faces.Reserve(Capacity*3/2);
        for(int I=0;I<Capacity;I+=4)Faces.Append({I,I+1,I+2,I,I+2,I+3});
        Mesh->CreateMeshSection_LinearColor(0,Vertices,Faces,Normals,UV,Paint,Tangents,false,false);
    }
    else Mesh->UpdateMeshSection_LinearColor(0,Vertices,Normals,UV,Paint,Tangents,false);
}
}
ADELightPaint::ADELightPaint()
{
    PrimaryActorTick.bCanEverTick=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Light")));
}
bool ADELightPaint::Prepare()
{
    auto Init=[&](DEPaint::FSheet& Layer,const TCHAR* Key,int Priority,bool Texture,bool Lit=false)
    {
        FString Path=FString(TEXT("/Game/Elder/Materials/M_"))+Key;
        auto* Material=LoadObject<UMaterialInterface>(nullptr,*Path);
        if(!Material)return false;
        auto* Component=NewObject<UProceduralMeshComponent>(this);
        Component->SetupAttachment(RootComponent);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetGenerateOverlapEvents(false);
        Component->SetCanEverAffectNavigation(false);
        Component->SetCastShadow(false);
        Component->SetTranslucentSortPriority(Priority);
        Component->SetMaterial(0,Material);
        Component->RegisterComponent();
        PaintComponents.Add(Component);
        Layer.Textured=Texture;Layer.Lit=Lit;Layer.Mesh=Component;
        return true;
    };
    return Init(Steel,TEXT("Matter"),0,false,true)&&Init(Cloud,TEXT("Breath"),1,true)&&
        Init(Silk,TEXT("Ember"),2,false)&&Init(Mist,TEXT("Heart"),3,true)&&
        Init(Fire,TEXT("Pyre"),4,true)&&Init(Light,TEXT("Cinder"),5,false)&&
        Init(HiddenEdge,TEXT("Aftersteel"),6,false)&&Init(Blood,TEXT("Sanguine"),3,true);
}
void ADELightPaint::Begin(FVector Eye,FRotator Facing,float Time)
{
    View.Align(Eye,Facing,Time);
    for(auto* Layer:{&Steel,&Silk,&Cloud,&Mist,&Fire,&Light,&HiddenEdge,&Blood})Layer->Begin(View);
}
int ADELightPaint::End()
{
    int N=0;
    for(auto* Layer:{&Steel,&Silk,&Cloud,&Mist,&Fire,&Light,&HiddenEdge,&Blood})
    {
        Layer->End();N+=Layer->Used/4;
    }
    return N;
}
void ADELightPaint::Palette(float Age)
{
    using namespace DEPaint;
    using Demi::Up;
    const Tint Gold(1,.43f,.083f),Blue(.06f,.53f,1);
    for(int I=0;I<6;++I)
    {
        V P={0,-2.15f+I*.86f,.09f};
        float T=Demi::Sat(Age*.35f);
        Cloud.Flare(P+Up*(.9f+T),.71f+T*.302f,Tint(.223f,.238f,.28f,.78f),32+int(T*15));
        Mist.Flare(P+Up*.666f,.54f,Tint(1,.635f,.41f,.953f),(int(Age*27)+I*7)&31,0,1.5f);
        Fire.Flare(P+Up*.24f,.64f,Tint(.83f,.257f,.006f,.31f),48);
        Fire.Flare(P+Up*1.86f,.47f,Alpha((I&1)?Gold:Blue,.75f),50+I%6);
        Steel.Facet(P,V{.18f,0,0},V{0,.16f,0},.23f,Gold);
    }
}
void ADELightPaint::Afterimage(const Demi::BladeWake& Trace,bool Danger)
{
    using namespace DEPaint;
    using Demi::Action;
    using Demi::Mix;
    if(!Danger&&Trace.size()>1&&Trace[Trace.size()-1].move==Action::HeroBladestorm)
        StormWake(Trace);
    for(int I=1;I<Trace.size();++I)
    {
        const auto& A=Trace[I-1];const auto& B=Trace[I];
        if(!A.link(B)||A.fade()+B.fade()<.014f||B.move==Action::HeroBladestorm)continue;
        if(B.move==Action::HeroExecutioner){FallingEdge(A,B);continue;}
        TemperedEdge(A,B);
    }
}
