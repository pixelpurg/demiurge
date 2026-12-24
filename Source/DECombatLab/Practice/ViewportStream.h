#pragma once
#include "CoreMinimal.h"
#if WITH_EDITOR
#include "Engine/GameViewportClient.h"
#include "HAL/PlatformProcess.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

namespace DEPlay
{
// Opt-in in a dedicated local game process. The viewport delegate delivers the
// actual player HUD. Back-pressure never drops a frame or advances the fight.
class FViewportStream
{
    FProcHandle Encoder;
    void* Writer=nullptr;
    FDelegateHandle Delegate;
    FString Folder;
    int Width=0,Height=0;
    bool Failed=false;
    bool Open(int W,int H)
    {
        Width=W;Height=H;
        const FString Tool=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/
            TEXT("../Exchange/Py/imageio_ffmpeg/binaries/ffmpeg-win-x86_64-v7.1.exe"));
        const FString Target=Folder/TEXT("PlayerView.mp4");
        if(!FPaths::FileExists(Tool)||FPaths::FileExists(Target))return false;
        void* Reader=nullptr;
        if(!FPlatformProcess::CreatePipe(Reader,Writer,true))return false;
        FString Args=FString::Printf(TEXT("-nostdin -hide_banner -loglevel error -n -f rawvideo -pix_fmt bgra -s %dx%d -framerate 60 -i pipe:0 -an -filter_threads 1 -vf scale=out_color_matrix=bt709:out_range=tv,format=yuv420p -c:v libx264 -preset veryfast -threads 3 -crf 15 -maxrate 22M -bufsize 26M -colorspace bt709 -color_primaries bt709 -color_trc bt709 -video_track_timescale 60000 -movflags +faststart \"%s\""),W,H,*Target);
        Encoder=FPlatformProcess::CreateProc(*Tool,*Args,false,true,true,nullptr,0,nullptr,nullptr,Reader);
        FPlatformProcess::ClosePipe(Reader,nullptr);
        return Encoder.IsValid();
    }
    void Write(int W,int H,const TArray<FColor>& Pixels)
    {
        if(Failed)return;
        if(!Writer&&!Open(W,H)){Failed=true;return;}
        if(Width!=W||Height!=H||Pixels.Num()!=W*H||!FPlatformProcess::IsProcRunning(Encoder)){Failed=true;return;}
        const int Bytes=Pixels.Num()*sizeof(FColor);
        int Count=0;
        if(!FPlatformProcess::WritePipe(Writer,reinterpret_cast<const uint8*>(Pixels.GetData()),Bytes,&Count)||Count!=Bytes)
        {
            Failed=true;return;
        }
        ++Delivered;
        if(Delivered%300==0)UE_LOG(LogTemp,Display,TEXT("DMLAB player view %d frames"),Delivered);
    }
public:
    int Delivered=0;
    explicit FViewportStream(FString Location):Folder(MoveTemp(Location))
    {
        Delegate=UGameViewportClient::OnScreenshotCaptured().AddRaw(this,&FViewportStream::Write);
    }
    bool Good(int Count)const{return !Failed&&Delivered==Count;}
    bool Close()
    {
        if(Delegate.IsValid())
        {
            UGameViewportClient::OnScreenshotCaptured().Remove(Delegate);
            Delegate.Reset();
        }
        if(Writer){FPlatformProcess::ClosePipe(nullptr,Writer);Writer=nullptr;}
        if(Encoder.IsValid())
        {
            FPlatformProcess::WaitForProc(Encoder);
            int32 Status=-1;
            if(!FPlatformProcess::GetProcReturnCode(Encoder,&Status)||Status!=0)Failed=true;
            FPlatformProcess::CloseProc(Encoder);
            Encoder=FProcHandle();
        }
        return !Failed&&Delivered>0;
    }
    ~FViewportStream(){Close();}
};
}
#endif
