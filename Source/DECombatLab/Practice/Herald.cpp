#include "Practice/Herald.h"
#include "Engine/World.h"
#include "Engine/Font.h"
#include "TextureResource.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"

bool ADEFieldHUD::Acquire()
{
    Temper=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Elder/Interface/T_UI_brass"));
    Atlas=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Elder/Light/T_Cartography"));
    if(!Temper||!Atlas)return false;
    Emblems.SetNum(Demi::Buffer::Count);
    for(int I=1;I<Emblems.Num();I++)
    {
        FString Name=TEXT("/Game/Elder/Interface/T_UI_");
        Name+=UTF8_TO_TCHAR(Demi::Card(Demi::Skill(I)).icon);
        Emblems[I]=LoadObject<UTexture2D>(nullptr,*Name);
        if(!Emblems[I])return false;
    }
    // Canvas checks for a live UFont even when the face is supplied as Slate font info.
    auto Face=[&](const TCHAR* Name)
    {
        auto* Font=NewObject<UFont>(this);
        Font->FontCacheType=EFontCacheType::Runtime;
        Font->GetMutableInternalCompositeFont()=FCompositeFont(NAME_None,Demi::LabData::Path(Name),
            EFontHinting::AutoLight,EFontLoadingPolicy::LazyLoad);
        return Font;
    };
    Antiqua=Face(TEXT("SourceSerif4-Semibold.ttf"));
    Plain=Face(TEXT("SourceSans3-Regular.ttf"));
    return true;
}
void ADEFieldHUD::DrawHUD()
{
    Super::DrawHUD();
    if(!Canvas||!Canvas->Canvas||!GetWorld())return;
    auto* Field=GetWorld()->GetAuthGameMode<ADEPracticeMode>();
    if(!Field||!Field->Live||!Temper||!Atlas)return;
    if(Field->Trial.MeasureContact)Field->Trial.Inspect(*Field);
    DEPanel::FHerald(*Field,*this,*Canvas).Surface();
}

namespace DEPanel
{
void FHerald::Color(FPane R,Ink Tone)
{
    if(Tone.A<=.001f||R.W<=.01f||R.H<=.01f)return;
    FCanvasTileItem Box(FVector2D(L.S*R.X,L.S*R.Y),FVector2D(L.S*R.W,L.S*R.H),Tone);
    Box.BlendMode=SE_BLEND_Translucent;
    Page.DrawItem(Box);
}
void FHerald::Frame(FPane R,Ink Body,float Weight)
{
    Color({R.X-3,R.Y-2,R.W+6,R.H+7},Fade(Black,.72f*Weight));
    Color(R,Fade(Clay,.94f*Weight));Color(R.In(1.7f),Fade(Black,Weight));
    Color(R.In(5),Fade(Body,Weight));
    Color({R.X+11,R.Y+5,R.W-22,1},Fade(Clay,.47f*Weight));
}
void FHerald::Stamp(UTexture2D* Image,FPane R,Ink Tint,FPane UV,float Degrees)
{
    if(!Image||!Image->GetResource()||R.W<.05f||R.H<.05f||Tint.A<.002f)return;
    FCanvasTileItem Item(FVector2D(R.X*L.S,R.Y*L.S),Image->GetResource(),FVector2D(R.W*L.S,R.H*L.S),
        FVector2D(UV.X,UV.Y),FVector2D(UV.X+UV.W,UV.Y+UV.H),Tint);
    Item.BlendMode=SE_BLEND_Translucent;
    if(Degrees!=0)
    {
        Item.Rotation.Yaw=Degrees;
        Item.PivotPoint=FVector2D(.5,.5);
    }
    Page.DrawItem(Item);
}
void FHerald::Plate(Trim What,FPane R,Ink Tint,float Degrees)
{
    const FPane& Tile=Ornaments[int(What)];
    Stamp(HUD.Temper,R,Tint,{(Tile.X+.5f)/1024.f,(Tile.Y+.5f)/1024.f,(Tile.W-1)/1024.f,(Tile.H-1)/1024.f},Degrees);
}
void FHerald::Words(const FString& Text,float X,float Y,float Size,Ink Tint,bool Title,bool Center,float Max)
{
    if(Tint.A<=.002f||Text.IsEmpty())return;
    const float Points=FMath::Max(8.f,FMath::RoundToFloat(L.S*Size*.759f));
    FSlateFontInfo Face(Title?HUD.Antiqua.Get():HUD.Plain.Get(),Points);
    FCanvasTextItem Glyph({FMath::RoundToDouble(X*L.S),FMath::RoundToDouble(Y*L.S)},FText::FromString(Text),Face,Tint);
    Glyph.bCentreX=Center;Glyph.bCentreY=true;
    if(Max>0)
    {
        // The fallback font on low-DPI displays can be wider than the target face.
        double Width=0;
        for(TCHAR C:Text)Width+=C==' '?.24f:C=='i'||C=='l'||C=='.'||C=='I'?.28f:FChar::IsUpper(C)?.683f:.513f;
        double Estimate=Width*Points/.75;
        if(Estimate>Max*L.S)Glyph.Scale=FVector2D(Max*L.S/Estimate);
    }
    Glyph.EnableShadow(Fade(Black,Tint.A),FVector2D(1,1.2));
    Page.DrawItem(Glyph);
}
void FHerald::Copy(FString Text,FPane R,float Height,Ink Tint)
{
    TArray<FString> Pieces;
    Text.ParseIntoArrayWS(Pieces);
    FString Row;
    const int Width=int(R.W/(Height*.49f));
    float Top=R.Y+Height*.5f;
    for(auto& Word:Pieces)
    {
        if(Row.Len()+Word.Len()+1>Width)
        {
            Words(Row,R.X,Top,Height,Tint,false,false,R.W);
            Top+=Height*1.24f;Row.Reset();
        }
        if(!Row.IsEmpty())Row.AppendChar(' ');
        Row+=Word;
    }
    if(!Row.IsEmpty())Words(Row,R.X,Top,Height,Tint,false,false,R.W);
}
void FHerald::Arc(UTexture2D* Image,FPane R,FPane UV,float Percentage,Ink Tone)
{
    if(!Image||!Image->GetResource()||Percentage<=.001f)return;
    const int Parts=FMath::Max(2,FMath::CeilToInt(64*Percentage));
    const FVector2D Centre{R.CX()*L.S,R.CY()*L.S};
    const FVector2D Sample{UV.CX(),UV.CY()};
    auto Locate=[&](int I){
        double Angle=2*UE_PI*I*Percentage/Parts;
        return FVector2D(FMath::Sin(Angle)*.5,-FMath::Cos(Angle)*.5);
    };
    TArray<FCanvasUVTri> Fan;
    Fan.SetNumUninitialized(Parts);
    FVector2D Dir=Locate(0);
    const FVector2D Bound(R.W*L.S,R.H*L.S),Portion(UV.W,UV.H);
    for(int I=0;I<Parts;I++)
    {
        FCanvasUVTri& Q=Fan[I];
        Q.V0_Pos=Centre;Q.V0_UV=Sample;
        Q.V1_Pos=Centre+Dir*Bound;Q.V1_UV=Sample+Dir*Portion;
        Dir=Locate(I+1);
        Q.V2_Pos=Centre+Dir*Bound;Q.V2_UV=Sample+Dir*Portion;
        Q.V0_Color=Q.V1_Color=Q.V2_Color=Tone;
    }
    FCanvasTriangleItem Shape(Fan,Image->GetResource());
    Shape.BlendMode=SE_BLEND_Translucent;
    Page.DrawItem(Shape);
}
void FHerald::Button(FPane R,FString Title,bool On)
{
    bool Lit=On||L.Over(R);
    Plate(Lit?Trim::Choice:Trim::Button,R);
    Words(Title,R.CX(),R.CY()-.5f,22,Lit?Sun:Parchment,false,true,R.W-27);
}
void FHerald::Compass(bool Full)
{
    FPane R=Full?L.Atlas:L.Map;
    float C=R.CX(),Y=R.CY();
    V Position=H.at();
    V P{.5f+Position.y/88,.5f-Position.x/88,0};
    float X=C,Z=Y;
    if(Full)
    {
        Color({0,0,L.W,L.H},Fade(Black,.73f));
        Frame(R.In(-12));
        Stamp(HUD.Atlas,R);
        X=R.X+P.x*R.W;Z=R.Y+P.y*R.H;
        Middle(TEXT("Elder Gate"),R.Y-61,42,Gold);
        Button(L.AtlasLeave,TEXT("×"));
        Middle(TEXT("M   ·   Close map"),R.Y+51+R.H,22,Parchment,0,false);
    }
    else
    {
        float Range=D.MapZoom==0?50:D.MapZoom==1?33.84f:22.4f;
        float Span=Range/88.f;
        float U=Clamp(P.x-Span*.5f,0,1-Span),V0=Clamp(P.y-Span*.5f,0,1-Span);
        FPane Core=R.In(.049f*R.W);
        Arc(HUD.Atlas,Core,{U,V0,Span,Span});
        X=Core.X+Core.W*(P.x-U)/Span;Z=Core.Y+Core.H*(P.y-V0)/Span;
        Plate(Trim::Compass,R);
        for(FPane Cap:{L.ZoomIn,L.ZoomOut})
        {
            Plate(Trim::Key,Cap.In(-4));
            Words(Cap.CX()==L.ZoomIn.CX()?TEXT("+"):TEXT("−"),Cap.CX(),Cap.CY()-1,25,Sun);
        }
        Plate(Trim::Plaque,At(C,R.Y+R.H+18,199,36));
        Words(TEXT("Elder Gate"),C,R.Y+R.H+18,21,Parchment,true);
        Plate(Trim::Key,At(C,R.Y+11,32,25));
        Words(TEXT("N"),C,R.Y+10,15,Blue,true);
    }
    const auto Degree=H.dir().yaw()*180/Pi;
    Plate(Trim::Pointer,At(X+1,Z+2,Full?43:32,Full?43:32),Black,Degree);
    Plate(Trim::Pointer,At(X,Z,Full?39:29,Full?39:29),White,Degree);
}
void FHerald::Settings()
{
    Color({0,0,L.W,L.H},Fade(Black,.634f));
    const auto R=L.Menu;
    const float A=R.X+55,Bx=L.CX+47;
    Frame(R);
    Color({L.CX,R.Y+118,1,687},Fade(Clay,.43f));
    Plate(Trim::Medallion,{R.X+37,R.Y+21,66,66});
    Words(TEXT("Combat practice"),R.X+119,R.Y+53,36,Gold,true,false);
    Words(TEXT("PAUSED"),L.CX+333,R.Y+53,18,Silver);
    Button(L.Close,TEXT("×"));
    Color({R.X+42,R.Y+102,R.W-84,1.2f},Fade(Clay,.48f));
    Words(TEXT("Skill keys"),A,R.Y+136,27,Parchment,true,false);
    for(int I=1;I<FDesk::Count;I++)
    {
        FPane Row=L.Rows[I];
        const bool Active=D.Rebind==Skill(I);
        if(Active||L.Over(Row))Color(Row,Active?Ink(.039f,.098f,.11f):Ink(.025f,.042f,.052f));
        else if(I%2)Color(Row,Ink(.011f,.021f,.026f));
        Stamp(HUD.Emblems[I],{Row.X+9,Row.Y+4,34,34});
        Words(UTF8_TO_TCHAR(Card(Skill(I)).title),Row.X+57,Row.CY(),22,Active?Blue:Parchment,false,false);
        Plate(Trim::Key,{Row.X+373,Row.Y+3,74,36});
        Words(Active?TEXT("…"):D.Names[I],Row.X+410,Row.CY(),21,Active?Blue:Sun);
    }
    Words(D.Rebind==Skill::None?TEXT("Select a skill. Bound keys swap places."):TEXT("Press a key. Esc cancels. Backspace restores."),A,R.Y+793,20,Silver,false,false,444);
    Words(TEXT("Graphics"),Bx,R.Y+136,27,Parchment,true,false);
    static const TCHAR* Profiles[]={TEXT("Performance"),TEXT("Balance"),TEXT("Quality")};
    for(int I=0;I<3;I++)Button(L.Quality[I],Profiles[I],D.Quality==I);
    Words(TEXT("Sound"),Bx,R.Y+279,27,Parchment,true,false);
    Button(L.Music,D.Music?TEXT("Music on"):TEXT("Music off"),D.Music);
    Button(L.Sounds,D.Sound?TEXT("Effects on"):TEXT("Effects off"),D.Sound);
    Words(TEXT("Left click"),Bx,R.Y+384,23,Parchment,true,false);
    Words(TEXT("Camera"),Bx+223,R.Y+384,23,Parchment,true,false);
    Button(L.LeftMode,D.MoveOnly?TEXT("Move only"):TEXT("Move + attack"),!D.MoveOnly);
    Button(L.Impulse,D.Shake?TEXT("Shake on"):TEXT("Shake off"),D.Shake);
    auto Row=[&](int N,const TCHAR* First,const TCHAR* Second){
        float Y=R.Y+470+N*24;
        Words(First,Bx,Y,20,Blue,false,false);
        Words(Second,Bx+175,Y,20,Parchment,false,false,254);
    };
    Row(0,TEXT("W A S D"),TEXT("Steer during Quick Cut"));
    Row(1,TEXT("Space   /   Shift"),TEXT("Jump or walk"));
    Row(2,TEXT("Tab   /   Hold RMB"),TEXT("Cycle target or face cursor"));
    Row(3,TEXT("M   /   Wheel"),TEXT("Map or camera distance"));
    Row(4,TEXT("F2"),TEXT("Study the last six seconds"));
    Button(L.Actions[0],TEXT("Resume"),true);
    Button(L.Actions[1],TEXT("Reset keys"));
    Button(L.Actions[2],TEXT("Restart fight"));
    Button(L.Actions[3],TEXT("Free practice"));
    Button(L.Actions[4],D.DisplayStats?TEXT("Hide FPS"):TEXT("Show FPS"));
    Button(L.Actions[5],TEXT("Quit game"));
    if(D.Toast>0)Words(D.Message,Bx,R.Y+793,19,Gold,false,false,438);
}
}
