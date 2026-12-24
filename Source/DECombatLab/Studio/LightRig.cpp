#include "Studio/LightRig.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/TextureCube.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/Scene.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"

namespace DEStudio
{
FDaylight::EHour FDaylight::Selected()
{
    // Select once per encounter configuration. Ambience and lighting use
    // the same profile even before the camera has been bound.
    static const EHour Choice=[]()
    {
        FString Set;
        if(FParse::Value(FCommandLine::Get(),TEXT("DEHour="),Set))
        {
            if(Set.Equals(TEXT("Blue"),ESearchCase::IgnoreCase))return EHour::BlueHour;
            if(Set.Equals(TEXT("Woodland"),ESearchCase::IgnoreCase))return EHour::Woodland;
        }
        return EHour::Afternoon;
    }();
    return Choice;
}
bool FDaylight::Create(UWorld* World,bool Studio)
{
    if(!World)return false;
    // Evaluate the same material set under different sources. No dye swaps
    // and no fixed darkness filter on action clips.
    Hour=Studio?EHour::Afternoon:Selected();
    const bool Blue=Twilight(),Green=Hour==EHour::Woodland;
    auto* Cube=LoadObject<UTextureCube>(nullptr,TEXT("/Game/Elder/Light/T_Canopy"));
    if(!Cube)return false;
    auto Source=[&](FRotator Direction,FLinearColor Tint,float Intensity,bool Shadows){
        auto* Owner=World->SpawnActor<ADirectionalLight>();
        auto* Light=CastChecked<UDirectionalLightComponent>(Owner->GetLightComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Owner->SetActorRotation(Direction);
        Light->SetLightColor(Tint);
        Light->SetIntensity(Intensity);
        Light->SetCastShadows(Shadows);
        Light->SetLightSourceAngle(Studio?2.6f:1.89f);
        if(Shadows)
        {
            Light->SetDynamicShadowDistanceMovableLight(Studio?1750.f:6290.f);
            Light->SetDynamicShadowCascades(Studio?2:4);
            Light->SetCascadeDistributionExponent(Studio?1.12f:1.f);
            Light->SetShadowBias(Studio?.34f:.292f);
            Light->ContactShadowLength=Studio?.019f:.0097f;
            Light->ShadowSharpen=Studio?.29f:.151f;
            Light->MarkRenderStateDirty();
        }
        return Owner;
    };
    if(Blue)Sun=Source(FRotator(-42,-114,0),FLinearColor(.316f,.643f,1.f),3.97f,true);
    else if(Green)Sun=Source(FRotator(-47,-154,0),FLinearColor(1,.864f,.614f),9.9f,true);
    else Sun=Source(Studio?FRotator(-41,146,0):FRotator(-31,-143,0),
        Studio?FLinearColor(1,.875f,.746f):FLinearColor(1,.737f,.441f),Studio?3.63f:10.34f,true);
    if(Studio)
    {
        Source(FRotator(-21,-29,0),FLinearColor(.62f,.77f,1),2.04f,false);
        Source(FRotator(-11,215,0),FLinearColor(.731f,.868f,1),.477f,false);
        Source(FRotator(-18,43,0),FLinearColor(1,.639f,.327f),2.469f,false);
    }
    else Source(FRotator(-48,21,0),Blue?FLinearColor(.38f,.231f,.74f):FLinearColor(.714f,.816f,1),Blue?.173f:.318f,false);
    if(!Studio)
    {
        // A warm reflection along hair, hammered surfaces and fur separates them from dappled shade.
        auto* Bounce=Source(FRotator(-18,152,0),Blue?FLinearColor(1.f,.538f,.241f):FLinearColor(1,.782f,.499f),Blue?4.43f:5.08f,false);
        auto* Window=Source(Blue?FRotator(-34,27,0):FRotator(-24,14,0),Blue?FLinearColor(.511f,.819f,1):FLinearColor(.714f,.839f,1),Blue?4.319f:Green?3.43f:2.79f,false);
        CastChecked<UDirectionalLightComponent>(Window->GetLightComponent())->SetLightingChannels(false,true,false);
        CastChecked<UDirectionalLightComponent>(Bounce->GetLightComponent())->SetLightingChannels(false,true,false);
        if(Blue||Green)
        {
            auto* Rim=Source(FRotator(-19,-123,0),Blue?FLinearColor(.347f,.785f,1.f):FLinearColor(1,.91f,.62f),Blue?5.16f:2.81f,false);
            CastChecked<UDirectionalLightComponent>(Rim->GetLightComponent())->SetLightingChannels(false,true,false);
        }
    }
    Sky=World->SpawnActor<ASkyLight>();
    auto* Ambient=Sky->GetLightComponent();
    Ambient->SetMobility(EComponentMobility::Movable);
    Ambient->SourceType=SLS_SpecifiedCubemap;
    Ambient->bLowerHemisphereIsBlack=false;
    Ambient->SetCubemap(Cube);
    Ambient->SetIntensity(Studio?.672f:Blue?.64f:Green?1.08f:.967f);
    Ambient->SetLightColor(Studio?FLinearColor(1,.94f,1):Blue?FLinearColor(.476f,.628f,1):
                           Green?FLinearColor(.816f,.985f,.956f):FLinearColor(.84f,.91f,1));
    Ambient->SetCastShadows(false);
    Ambient->RecaptureSky();
    if(!Studio)
    {
        Mist=World->SpawnActor<AExponentialHeightFog>();
        Mist->SetActorLocation(FVector(0,0,460));
        auto* Haze=Mist->GetComponent();
        Haze->SetFogDensity(.049f);
        Haze->SetFogHeightFalloff(.193f);
        Haze->SetStartDistance(3425.f);
        Haze->SetFogInscatteringColor(Blue?FLinearColor(.166f,.211f,.445f):FLinearColor(.587f,.594f,.649f));
        Haze->SetDirectionalInscatteringColor(Blue?FLinearColor(.288f,.623f,.974f):FLinearColor(1,.744f,.457f));
        Haze->SetDirectionalInscatteringExponent(3.6f);
        Haze->SetFogMaxOpacity(.61f);
        Haze->SetVolumetricFog(true);
        Haze->SetVolumetricFogScatteringDistribution(.47f);
        Haze->SetVolumetricFogAlbedo(Blue?FColor(159,209,255):FColor(255,235,199));
        Haze->SetVolumetricFogDistance(7060.f);
        Haze->SetVolumetricFogStartDistance(2050.f);
        Haze->SetVolumetricFogNearFadeInDistance(560.f);
        Haze->SetVolumetricFogExtinctionScale(.982f);
    }
    return true;
}
void FDaylight::Camera(ACameraActor* Eye,bool Studio)const
{
    auto* Component=Eye->GetCameraComponent();
    Component->SetConstraintAspectRatio(false);
    Component->SetPostProcessBlendWeight(1.f);
    auto& V=Component->PostProcessSettings;
    V.bOverride_AutoExposureMethod=true;V.AutoExposureMethod=AEM_Manual;
    V.bOverride_AutoExposureApplyPhysicalCameraExposure=true;V.AutoExposureApplyPhysicalCameraExposure=false;
    V.bOverride_AutoExposureBias=true;V.AutoExposureBias=Studio?-.13f:Exposure();
    V.bOverride_VignetteIntensity=true;V.VignetteIntensity=Studio?.42f:.377f;
    V.bOverride_MotionBlurAmount=true;V.MotionBlurAmount=0;
    V.bOverride_LensFlareIntensity=true;V.LensFlareIntensity=0;
    V.bOverride_BloomIntensity=true;V.BloomIntensity=Studio?.178f:.318f;
    V.bOverride_BloomThreshold=true;V.BloomThreshold=Studio?1.22f:.991f;
    V.bOverride_AmbientOcclusionIntensity=true;V.AmbientOcclusionIntensity=1.09f;
    V.bOverride_AmbientOcclusionRadiusInWS=true;V.AmbientOcclusionRadiusInWS=true;
    V.bOverride_AmbientOcclusionRadius=true;V.AmbientOcclusionRadius=Studio?43.f:109.f;
    V.bOverride_AmbientOcclusionPower=true;V.AmbientOcclusionPower=1.84f;
    V.bOverride_AmbientOcclusionFadeDistance=true;V.AmbientOcclusionFadeDistance=8000.f;
    V.bOverride_ColorContrast=true;V.ColorContrast=FVector4(1,1,1,Studio?1.:1.056);
    V.bOverride_ColorSaturation=true;V.ColorSaturation=FVector4(1,1,1,Studio?1.:Hour==EHour::Woodland?1.047:Twilight()?.984:.938);
    V.bOverride_ColorGainShadows=true;V.ColorGainShadows=Shade(0);
    if(!Studio)
    {
        V.bOverride_ColorGainHighlights=true;V.ColorGainHighlights=FVector4(1.069,1.01,.964,1.);
        V.bOverride_ColorSaturationShadows=true;V.ColorSaturationShadows=FVector4(1.,1.,1.,.881);
    }
}
}
