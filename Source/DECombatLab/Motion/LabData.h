#pragma once
#include "CoreMinimal.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Motion/EdgeTracks.h"
#include "Motion/Tread.h"
#include "Motion/GuardLibrary.h"
#include "Ground/Survey.h"

namespace Demi
{
struct LabData
{
    Library edges;
    Survey clearing;
    Tread gait;
    Hands hands;
    GuardLibrary guard;
    static FString Path(const TCHAR* File){return FPaths::ProjectContentDir()/TEXT("CombatData")/File;}
    template<class C> static bool Read(const TCHAR* File,C& Into)
    {
        TArray<uint8> Bytes;
        return FFileHelper::LoadFileToArray(Bytes,*Path(File)) && Into.load(Bytes.GetData(),Bytes.Num());
    }
    bool Open()
    {
        return Read(TEXT("Edges.demb"),edges)&&Read(TEXT("Gate.dmap"),clearing)&&Read(TEXT("Tread.dpm"),gait)&&Read(TEXT("Hands.dpg"),hands)&&Read(TEXT("Guard.dgr"),guard);
    }
};
}
