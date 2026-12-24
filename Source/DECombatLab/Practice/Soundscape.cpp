#include "Practice/Soundscape.h"

namespace DEPlay
{
using namespace Demi;
using Snd=Sound;
void FSoundscape::Reset(ADEAmbience* Mixer)
{
    if(Mixer)Mixer->Strike({Sound::Silent,0,1,0,0,0,0,-1});
    Birds=1.68f;Breath=2.23f;Talk=Steps=Damage=Search=0;
}
void FSoundscape::Tick(const Fight& Battle,ADEAmbience* Mixer,float Delta,bool Paused)
{
    if(!Mixer)return;
    MixState S;
    S.music=Music;S.effects=Effects;S.paused=Paused;
    const auto& H=Battle.hero();const auto& K=Battle.king();
    S.beat=Battle.finale.running()?Chapter::Wings:
        Battle.scene==Stage::Won&&Battle.phase<6.7f?Chapter::Victory:
        Battle.freeRoam()||Battle.outcome()?Chapter::Glade:
        Battle.scene==Stage::Pack?Chapter::Hunt:
        Battle.scene==Stage::Silence||Battle.scene==Stage::Sentry?Chapter::Warden:K.wings?Chapter::Wings:Chapter::Giant;
    if(Search<=0)
    {
        // A coarse survey every half second. The brook stays put as the player turns.
        Search=.42f;
        float Distance=29;
        V Place=H.at();
        for(int X=-10;X<=10;++X)for(int Y=-10;Y<=10;++Y)
        {
            V Test=H.at()+V{1.17f*X,1.17f*Y,0};
            float D=Gap(Test,H.at());if(D>Distance||!Battle.map.get(Test).water())continue;
            Distance=D;Place=Test;
        }
        Volume=.06f+.77f*(1-Ease(.93f,13.7f,Distance));
        Pan=Clamp((Place.y-H.at().y)*.137f,-.89f,.89f);
    }
    S.water=Volume;S.streamSide=Pan;S.air=Battle.freeRoam()?.87f:.53f;
    for(const auto& Z:Battle.hazards)
    {
        if(Z.kind!=Risk::Bottle||Z.warning())continue;
        S.heat=.95f*(1-Ease(2,12,Gap(Z.at,H.at())));S.fireSide=Clamp((Z.at.y-H.at().y)/7.f,-.8f,.8f);
    }
    Mixer->SetScene(S);
    if(Paused||Delta<=0)return;
    Decay(Search,Delta);Decay(Talk,Delta);Decay(Steps,Delta);Decay(Damage,Delta);
    Decay(Birds,Delta);Decay(Breath,Delta);
    if(!Effects)return;
    if(Birds<=0)
    {
        float Variation=Rule::Die(unsigned(++Note)*719);
        Birds=Mix(3.2f,6.9f,Variation);
        if(S.beat==Chapter::Glade||S.beat==Chapter::Hunt)
            Mixer->Strike({Variant(Snd::fx_bird0,Note%5),S.beat==Chapter::Glade?.139f:.057f,.932f+Variation*.158f,Variation*1.7f-.85f});
    }
    if(Breath<=0)
    {
        Breath=Mix(2.1f,3.25f,Rule::Die(unsigned(Battle.tick)));
        if(H.live()&&(H.life<85||H.travelled.sq()>19))
            Mixer->Strike({Snd::fx_breath,H.life<85?.185f:.083f,1.03f,-.08f});
    }
}
void FSoundscape::Play(ADEAmbience* Mixer,const Fight& Battle,const Notice& N)
{
    if(!Mixer||!Effects)return;
    const auto& H=Battle.hero();auto A=N.move;
    const auto& F=Battle.bodies[N.from>=0?N.from:0];
    bool Wolf=F.wolf();
    float Pitch=F.giant?.776f:F.echo()?1.154f:1;
    float Variance=.953f+.095f*Rule::Die(unsigned(N.tick*347+N.from*29+N.pass*13+17));
    V At=N.at;
    float Distance=Gap(H.at(),At);
    float PanHere=Clamp((At.y-H.at().y)*.109f,-.82f,.82f);
    auto SoundAt=[&](Snd Id,float Gain,float PitchBend=1,float Body=0,int Delay=0,int Group=0)
    {
        if(!Mixer->Strike({Id,Gain,PitchBend*Variance,PanHere,Distance,Delay,Body,Group}))++Dropped;
        ++Total;
    };
    auto Swing=[&](Snd Id,float Gain){SoundAt(Id,Gain,Pitch,.06f,0,40+N.from);};
    switch(N.what)
    {
    case Signal::Arrival:
        if(F.primary())SoundAt(Snd::fx_arrival,.58f,.92f,.43f);
        else if(F.echo()&&!N.number)SoundAt(Snd::fx_thorn_emerge,.41f,1,.39f);
        break;
    case Signal::Step:
        if(Wolf)
        {
            if(Steps<=0){SoundAt(Variant(Snd::fx_wolf_paw_a,N.number%3),.082f+.009f*N.amount);Steps=.048f;}
        }
        else if(F.traveler())
        {
            auto Tile=Battle.map.get(F.at());
            auto Surface=Tile.stone>104?Snd::fx_stone0:Tile.earth>87?Snd::fx_gravel0:Snd::fx_grass0;
            SoundAt(Variant(Surface,N.number%4),N.amount<2?.106f:.181f);
            SoundAt(Variant(Snd::fx_mail0,N.number%4),.071f,1,0,1679);
        }
        else SoundAt(Variant(Snd::fx_Sabaton1,N.number%4),F.giant?.33f:F.echo()?.088f:.173f,Pitch,F.giant?.146f:0.f);
        break;
    case Signal::Bark:
    {
        int Choice=(N.tick+N.from)%2;
        Snd Id=N.number==1?Snd::fx_wolf_howl:N.number==2?Snd::fx_wolf_breath:
            N.number==3?Variant(Snd::fx_wolf_growl_a,Choice):N.number==4?Snd::fx_wolf_snarl_a:Snd::fx_wolf_snarl_b;
        SoundAt(Id,N.number>=4?.329f:N.number==1?.254f:.134f,1-.034f*(N.from-Hounds),0,0,N.from+1);
        break;
    }
    case Signal::JumpOff:
        SoundAt(F.traveler()?Snd::fx_cloth:Snd::fx_thorn_vault,F.traveler()?.25f:.48f,Pitch);
        if(F.traveler())SoundAt(Snd::fx_rustle,.14f,1.05f,0,1176);
        break;
    case Signal::JumpLand:
        SoundAt(A==Action::HeroHeroicLeap?Snd::fx_leap_land:F.traveler()?Snd::fx_drop0:Snd::fx_thorn_heel,
            F.traveler()&&A!=Action::HeroHeroicLeap?.292f:.51f,Pitch,F.traveler()?.215f:.53f);
        break;
    case Signal::Start:
        if(Wolf)break;
        if(F.traveler())
        {
            if(A==Action::HeroBrace)SoundAt(Snd::fx_brace,.31f);
            if(A==Action::HeroBladestorm)SoundAt(Snd::fx_bladestorm,.412f,1,.208f,0,22);
            if(A==Action::HeroBattleFrenzy)SoundAt(Snd::fx_frenzy,.43f);
            if(A==Action::HeroCharge)SoundAt(Snd::fx_charge,.421f);
            if(A==Action::HeroHeroicLeap)SoundAt(Snd::fx_leap,.384f);
            if(A==Action::HeroStormHammer||A==Action::HeroChainHook)SoundAt(Snd::fx_rattle,.171f);
        }
        else if(Ordinary(A))
        {
            SoundAt(A==Action::GuardToll||A==Action::HartToll?Snd::fx_warn1:Snd::fx_warn0,F.echo()?.117f:.285f,Pitch,0,0,N.from+1);
        }
        else
        {
            auto Id=A==Action::HartFireFlask?Snd::fx_thorn_wick:A==Action::HartStormRift?Snd::fx_thorn_vault:
                A==Action::HartUnseal?Snd::fx_thorn_rise:
                A==Action::HartNightfall?Snd::fx_thorn_pinions:A==Action::HartHartCharge?Snd::fx_thorn_rush:
                A==Action::HartJudgement?Snd::fx_thorn_charge:A==Action::HartFireFront?Snd::fx_thorn_cinder:
                A==Action::HartBeamLeap?Snd::fx_thorn_vault:Snd::fx_thorn_call;
            SoundAt(Id,.467f,1,.194f,0,N.from+1);
        }
        break;
    case Signal::Cast:
        if(Wolf){Swing(N.from%2?Snd::fx_wolf_bite_a:Snd::fx_wolf_bite_b,.322f);break;}
        if(Ordinary(A))
        {
            Snd Id;
            if(F.traveler())
            {
                Id=Basic(A)?(A==Action::HeroCut?Snd::fx_cut:Snd::fx_return):
                   A==Action::HeroExecutioner?Snd::fx_blow:A==Action::HeroCrosscut?(N.pass?Snd::fx_cross_back:Snd::fx_cross):
                   A==Action::HeroReapingCircle?Snd::fx_circle:Variant(Snd::fx_turn_back,N.pass%3);
            }
            else Id=A==Action::HartToll||A==Action::GuardToll?Snd::fx_toll:
                A==Action::HartThornWheel?Snd::fx_turn_low:A==Action::HartRakingDash?Snd::fx_rush:Snd::fx_reap;
            if(A==Action::HeroBladestorm)
            {
                // A progressive air cut on each physical pass. One group
                // stops the old wind when the next edge takes over.
                const float Sweep=(N.pass&1)?1.f:-1.f;
                PanHere=Clamp(PanHere+Sweep*.32f,-.73f,.73f);
                const float Tilt=.96f+.083f*std::sin(float(N.pass)*1.47f);
                SoundAt(Id,N.pass%3?.244f:.287f,Tilt,.06f,0,40+N.from);
            }
            else if(!F.traveler()&&!F.echo())
            {
                // Coil and return keep the same physical pass events but
                // sweep different bands, like the poll and the cutting bit.
                float Tone=1.f,Loud=.363f;
                if(A==Action::HartLowSweep){Id=Snd::fx_turn_low;Tone=.927f;}
                else if(A==Action::HartAntlerRise){Id=Snd::fx_turn_high;Tone=1.09f;}
                else if(A==Action::HartThornWheel){Tone=(N.pass&1)?1.06f:.936f;Loud=.321f;}
                else if(A==Action::HartTwinFang){Tone=N.pass?1.19f:.928f;Loud=N.pass?.383f:.334f;}
                else if(A==Action::HartIronBeak){Id=Snd::fx_toll;Tone=1.171f;}
                else if(A==Action::GuardToll)Tone=1.073f;
                else if(A==Action::HartRakingDash)Tone=1.086f;
                SoundAt(Id,Loud,Pitch*Tone,F.giant?.113f:.066f,0,40+N.from);
            }
            else Swing(Id,F.echo()?.16f:A==Action::HeroExecutioner?.412f:.351f);
        }
        else if(A==Action::HeroPummel)Swing(Snd::fx_pummel,.369f);
        else if(A==Action::HeroStormHammer)Swing(Snd::fx_storm,.47f);
        else if(A==Action::HeroChainHook)Swing(Snd::fx_hook,.42f);
        break;
    case Signal::Cure:SoundAt(Snd::fx_last0,.452f,1,.17f);break;
    case Signal::Abort:
        if(A==Action::HeroBladestorm)
        {
            SoundAt(Snd::Silent,0,1,0,0,22);SoundAt(Snd::fx_storm_brake,.364f);
        }
        else if(!F.traveler())SoundAt(Snd::Silent,0,1,0,0,N.from+1);
        break;
    case Signal::Refused:if(Talk<=0){SoundAt(Snd::fx_deny,.12f);Talk=.39f;}break;
    case Signal::Burst:
        if(A==Action::HartNightfall)
        {
            SoundAt(Snd::fx_thorn_ruin,.715f,.992f,.94f);
            // A few fragments reach the floor after the joint impact.
            const float Centre=PanHere;
            PanHere=Clamp(Centre-.39f,-.84f,.84f);
            SoundAt(Snd::fx_gravel2,.213f,.84f,0,10071);
            PanHere=Clamp(Centre+.45f,-.84f,.84f);
            SoundAt(Snd::fx_stone1,.172f,.68f,0,16711);
        }
        if(A==Action::HartStormRift)SoundAt(Snd::fx_thorn_thunder,.647f,1,.53f);
        if(A==Action::HartFireFront)SoundAt(Snd::fx_thorn_front,.483f);
        if(A==Action::HartJudgement)SoundAt(Snd::fx_thorn_ray,.509f,1,.24f,0,N.from+1);
        if(A==Action::HartStomp)SoundAt(Snd::fx_thorn_heel,.585f,.88f,.52f);
        break;
    case Signal::Armed:if(A==Action::HartFireFlask)SoundAt(Snd::fx_thorn_break,.591f,1,.47f);break;
    case Signal::Deflect:SoundAt(Snd::fx_brace_hit,.49f,1,.293f);break;
    case Signal::Contact:
    {
        if(N.detail&Ground)
        {
            if(!(N.detail&Glance))SoundAt(A==Action::HartJudgement?Snd::fx_thorn_scorch:Snd::fx_down0,.47f,.87f,.64f);
            break;
        }
        if(Damage>0&&!(N.detail&Critical))break;
        Damage=.033f;
        const bool Heavy=N.detail&Solid;
        const auto& Receiver=Battle.bodies[N.to];
        Snd Impact=Receiver.wolf()?Variant(Snd::fx_wolf_hide_a,(N.tick+N.to)%3):
            Wolf?Variant(Snd::fx_wolf_close_a,N.tick%2):A==Action::HeroCrosscut?Snd::fx_cross_hit:
            A==Action::HeroExecutioner?Snd::fx_blow_hit:A==Action::HeroReapingCircle?Snd::fx_circle_hit:
            A==Action::HeroPummel?Snd::fx_pummel_hit:A==Action::HeroStormHammer?Snd::fx_storm_hit:
            A==Action::HeroCharge?Snd::fx_charge_hit:A==Action::HeroChainHook?Snd::fx_hook_set:
            A==Action::HeroBladestorm?Snd::fx_storm_bite:Variant(Snd::fx_hit0,N.tick%8);
        if(A==Action::HeroExecutioner&&!Receiver.wolf())
        {
            SoundAt(Impact,.748f,.956f,.876f);
            PanHere=Clamp(PanHere+N.velocity.y*.013f,-.71f,.71f);
            SoundAt(Snd::fx_mail2,.176f,1.24f,0,3420);
        }
        else if(A==Action::HeroBladestorm&&!Receiver.wolf())
        {
            const bool Accent=N.pass%3==0||Heavy;
            SoundAt(Impact,Accent?.597f:.445f,(N.pass&1)?1.084f:.944f,Accent?.49f:.23f);
        }
        else SoundAt(Impact,Heavy?.633f:Wolf?.356f:.49f,.995f,Heavy?.77f:Wolf?.171f:.354f);
        if(N.detail&Critical)SoundAt(Snd::fx_steel_crit,.351f,1,.216f,703);
        if(Receiver.wolf()&&Receiver.live()&&Talk<=0)
        {
            SoundAt(Variant(Snd::fx_wolf_hurt_a,N.tick%2),.28f,1,0,916,N.to+1);Talk=.54f;
        }
        if(Receiver.traveler()&&Talk<=0)
        {
            SoundAt(Variant(Snd::fx_voice0,(N.tick/3)%6),.213f,1,0,891);Talk=.862f;
        }
        break;
    }
    case Signal::Pull:SoundAt(Snd::fx_hook_reel,.371f);break;
    case Signal::BodyLand:
        if(Wolf)
        {
            SoundAt(Variant(Snd::fx_spill_a,F.stamp&1),.314f+.087f*N.amount,1.037f,.074f);
            break;
        }
        SoundAt(Snd::fx_shoulder_fall,.236f+.246f*N.amount,.976f,.39f*N.amount);
        SoundAt(Snd::fx_mail2,.196f,.871f,0,1536);
        SoundAt(Snd::fx_iron_fall,.259f,1.18f,0,3800);
        break;
    case Signal::Offer:
        SoundAt(Snd::fx_summons,.546f,.984f,.223f,7200);
        SoundAt(Snd::fx_iron_fall,.657f,.776f,.374f,33960);
        break;
    case Signal::Execute:
        SoundAt(Snd::fx_rattle,.391f,.899f,.2f);
        SoundAt(Snd::fx_hook,.54f,.866f,.184f,10100);
        break;
    case Signal::Latch:
        SoundAt(Snd::fx_hook_set,.654f,.68f,.556f);
        SoundAt(Snd::fx_hook_reel,.517f,.93f,.18f,4811);
        SoundAt(Snd::fx_blow,.52f,.744f,.213f,29184);
        break;
    case Signal::Sever:
        SoundAt(Snd::fx_blow_hit,.61f,.68f,.951f);
        SoundAt(Snd::fx_antler_snap,.751f,.923f,.36f,1866);
        SoundAt(Snd::fx_steel_crit,.33f,.67f,.11f,3780);
        SoundAt(Snd::fx_down1,.37f,.623f,.21f,16384);
        SoundAt(Snd::fx_shoulder_fall,.588f,.684f,.48f,29952);
        SoundAt(Snd::fx_iron_fall,.311f,.895f,0,48128);
        break;
    case Signal::FinishLand:
        SoundAt(Snd::fx_leap_land,.371f,.861f,.432f);
        SoundAt(Snd::fx_mail2,.167f,1.114f,0,2180);
        break;
    case Signal::Down:
        if(Wolf)
        {
            // Stop this animal's last growl/hurt voice. Neighbours keep theirs.
            SoundAt(Snd::Silent,0,1,0,0,N.from+1);
            // Assign a permutation per encounter so even a simultaneous
            // four-body cleave cannot play two copies of the same waveform.
            const int Take=(N.from-Hounds+int(Battle.seed&3u))&3;
            const float Punch=F.descent.shock;
            SoundAt(Variant(Snd::fx_rupture_a,Take),.743f+.135f*Punch,1.066f-.116f*Punch,.367f);
            break;
        }
        if(F.descent.mortal&&F.descent.cut)
            SoundAt(Variant(Snd::fx_seam_a,(N.tick+F.stamp)&1),.398f,.877f,.26f,373);
        SoundAt(N.from?Snd::fx_down1:Snd::fx_down0,F.echo()?.273f:.488f,Pitch,.494f);
        break;
    default:break;
    }
}
}
