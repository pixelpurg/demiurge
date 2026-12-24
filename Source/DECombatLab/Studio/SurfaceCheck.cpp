#include "Studio/SurfaceCheck.h"
#include "Engine/World.h"
#include "Misc/App.h"
#if WITH_EDITOR
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UObjectIterator.h"
#include "MaterialShared.h"
#include "SceneInterface.h"
#include "ShaderCompiler.h"
#include "RenderingThread.h"
#include "AssetCompilingManager.h"
#endif
namespace DEStudio
{
bool CheckSurfaces(UWorld* World)
{
#if WITH_EDITOR
    if(World&&World->Scene&&FApp::CanEverRender())
    {
        World->SendAllEndOfFrameUpdates();
        FlushRenderingCommands();
        FAssetCompilingManager::Get().FinishAllCompilation();
        auto Platform=World->Scene->GetShaderPlatform();
        int Checked=0,Deferred=0,Failed=0;
        TArray<UMaterialInterface*> Loaded;
        for(TObjectIterator<UMaterialInterface> It;It;++It)
            if(!It->HasAnyFlags(RF_ClassDefaultObject)&&It->GetPathName().StartsWith(TEXT("/Game/Elder/Materials/")))
                Loaded.Add(*It);
        if(GShaderCompilingManager&&GShaderCompilingManager->GetNumRemainingJobs())
            GShaderCompilingManager->FinishAllCompilation();
        for(UMaterialInterface* Surface:Loaded)
        {
            if(!Surface->IsComplete()||Surface->IsCompiling())
            {
                ++Deferred;
                Surface->EnsureIsComplete();
            }
            auto* Resource=Surface->GetMaterialResource(Platform);
            ++Checked;
            if(!Resource||!Resource->GetGameThreadShaderMap()||Resource->GetCompileErrors().Num())
            {
                ++Failed;
                UE_LOG(LogTemp,Error,TEXT("DMLAB unavailable material %s"),*Surface->GetPathName());
                if(Resource)for(const auto& Reason:Resource->GetCompileErrors())
                    UE_LOG(LogTemp,Error,TEXT("DMLAB %s"),*Reason);
            }
        }
        if(GShaderCompilingManager)GShaderCompilingManager->FinishAllCompilation();
        FlushRenderingCommands();
        UE_LOG(LogTemp,Display,TEXT("DMLAB checked %d surfaces including instances, %d awaited, %d failed"),Checked,Deferred,Failed);
        if(Failed||!Checked)return false;
    }
#endif
    return true;
}
}
