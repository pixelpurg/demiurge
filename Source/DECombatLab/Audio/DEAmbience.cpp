#include "Audio/DEAmbience.h"
#include "Sound/SoundWaveProcedural.h"
#include "Components/AudioComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

struct FDEStream
{
    TArray<uint8> Stems,Drum,Record;
    Demi::Field Mixer;
    std::atomic<uint32> State{3};
    std::atomic<float> Air{1},Water{.3f},Fire{0},Bank{.65f},Flame{0};
    std::atomic<uint64> Total{0};
    std::atomic<int32> Captured{0};
    std::atomic<int> Voices{0},Reduction{0},Events{0};
    bool Read()
    {
        const auto Directory=FPaths::ProjectContentDir()/TEXT("CombatData");
        if(!FFileHelper::LoadFileToArray(Stems,*(Directory/TEXT("Greywatch.dsc")))||
           !FFileHelper::LoadFileToArray(Drum,*(Directory/TEXT("Briar.dfx"))))return false;
        return Mixer.score.attach(Stems.GetData(),Stems.Num())&&Mixer.attach(Drum.GetData(),Drum.Num());
    }
    void Set(const Demi::MixState& S)
    {
        Air.store(S.air);Water.store(S.water);Fire.store(S.heat);
        Bank.store(S.streamSide);Flame.store(S.fireSide);
        State.store((uint32(S.beat)<<8)|(S.paused?4u:0u)|(S.effects?2u:0u)|(S.music?1u:0u));
    }
    void Supply(USoundWaveProcedural* Source,int32 Wanted)
    {
        int16 Buffer[2048];
        auto Value=State.load();
        Demi::MixState Mix;
        Mix.music=(Value&1u)!=0;Mix.effects=(Value&2u)!=0;Mix.paused=(Value&4u)!=0;
        Mix.beat=Demi::Chapter(Value>>8);
        Mix.air=Air.load();Mix.water=Water.load();Mix.heat=Fire.load();
        Mix.streamSide=Bank.load();Mix.fireSide=Flame.load();
        int32 Left=(Wanted+1)/2;
        while(Left>0)
        {
            int32 N=FMath::Min(1024,Left);
            Mixer.mix(Buffer,N,Mix);
            auto* Bytes=reinterpret_cast<const uint8*>(Buffer);
            Source->QueueAudio(Bytes,N*4);
            int32 At=Captured.load();
            if(At<Record.Num())
            {
                const int32 Step=FMath::Min(Record.Num()-At,N*4);
                FMemory::Memcpy(Record.GetData()+At,Bytes,Step);
                Captured.store(At+Step);
            }
            Left-=N;
        }
        Total.store(Mixer.score.cursor());
        Voices.store(Mixer.maximum);
        Reduction.store(Mixer.limited);
        Events.store(Mixer.plays);
    }
};
ADEAmbience::ADEAmbience()
{
    PrimaryActorTick.bCanEverTick=false;
    Speaker=CreateDefaultSubobject<UAudioComponent>(TEXT("Stage"));
    SetRootComponent(Speaker);
    Speaker->bAutoActivate=false;
    Speaker->bAllowSpatialization=false;
    Speaker->bIsUISound=true;
    Speaker->bStopWhenOwnerDestroyed=true;
}
bool ADEAmbience::Open()
{
    if(Transport.IsValid())return true;
    auto Shared=MakeShared<FDEStream,ESPMode::ThreadSafe>();
    if(!Shared->Read())return false;
    int32 Seconds=0;
    if(FParse::Value(FCommandLine::Get(),TEXT("DEAudioSeconds="),Seconds)&&Seconds>0)
        Shared->Record.SetNumUninitialized(192000*FMath::Min(Seconds,300));
    Transport=Shared;
    Wave=NewObject<USoundWaveProcedural>(this,TEXT("Nightwatch"));
    Wave->SetSampleRate(48000);
    Wave->NumChannels=2;
    Wave->Duration=INDEFINITELY_LOOPING_DURATION;
    Wave->bLooping=false;
    Wave->bProcedural=true;
    Wave->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
    Wave->OnSoundWaveProceduralUnderflow.BindLambda([Shared](USoundWaveProcedural* Source,int32 Samples)
    {
        Shared->Supply(Source,Samples);
    });
    Speaker->SetSound(Wave);Speaker->Play();
    return true;
}
bool ADEAmbience::Strike(Demi::Cue Sound){return Transport&&Transport->Mixer.push(Sound);}
void ADEAmbience::SetScene(const Demi::MixState& Scene){if(Transport)Transport->Set(Scene);}
uint64 ADEAmbience::Rendered()const{return Transport?Transport->Total.load():0;}
void ADEAmbience::SavePreview()const
{
    if(!Transport)return;
    const int32 Bytes=Transport->Captured.load();
    UE_LOG(LogTemp,Display,TEXT("DMLAB audio frames %llu, events %d, voices %d, limiter %d, captured %d"),Rendered(),
        Transport->Events.load(),Transport->Voices.load(),Transport->Reduction.load(),Bytes);
    if(Bytes<=0)return;
    FString Dir=FPaths::ProjectSavedDir()/TEXT("Review");
    IFileManager::Get().MakeDirectory(*Dir,true);
    const FString Target=Dir/TEXT("Encounter.s16le");
    FFileHelper::SaveArrayToFile(MakeArrayView<const uint8>(Transport->Record.GetData(),Bytes),*Target);
}
void ADEAmbience::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Transport){Speaker->Stop();SavePreview();Transport.Reset();}
    Super::EndPlay(Reason);
}
