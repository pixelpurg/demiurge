#pragma once
#include "CoreMinimal.h"
class UWorld;
class ACameraActor;
class ADirectionalLight;
class ASkyLight;
class AExponentialHeightFog;
namespace DEStudio
{
    struct FDaylight
    {
        enum class EHour : uint8 { Afternoon, Woodland, BlueHour };
        EHour Hour=EHour::Afternoon;
        static EHour Selected();
        bool Twilight()const{return Hour==EHour::BlueHour;}
        float Exposure()const{return Twilight()?.038f:.156f;}
        FVector4 Shade(float Accent)const
        {
            return Twilight()?FVector4(.923-.043*Accent,.994,1.092+.047*Accent,1.):
                FVector4(.965-.067*Accent,1.-.014*Accent,1.075+.081*Accent,1.);
        }
        ADirectionalLight* Sun=nullptr;
        ASkyLight* Sky=nullptr;
        AExponentialHeightFog* Mist=nullptr;
        bool Create(UWorld* World,bool Studio);
        void Camera(ACameraActor* Eye,bool Studio)const;
    };
}
