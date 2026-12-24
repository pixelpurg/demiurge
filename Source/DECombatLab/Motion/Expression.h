#pragma once
#include "Motion/EdgeTracks.h"
namespace Demi
{
// The Traveler keeps the paired gaze, blink, articulation and jaw shapes. Additional
// left and right accents are measured on a local RigLogic rig and fitted in Blender.
struct Expression
{
    enum Index:int {Blink,Left,Right,Upward,Downward,Knit,Lift,Squint,Sneer,Press,Exhale,
        ArchL,ArchR,CheekL,CheekR,FlareL,FlareR,FurrowL,FurrowR,SnarlL,SnarlR,DrawL,DrawR,StrainL,StrainR,GrimaceL,GrimaceR,Count};
    static constexpr int RawCount=39;
    inline static constexpr const char* ShapeNames[Count]={"Helm_Blink","Helm_LookLeft","Helm_LookRight","Helm_LookUp",
        "Helm_LookDown","Helm_Knit","Helm_Lift","Helm_Squint","Helm_Sneer","Helm_Press","Helm_Exhale",
        "Helm_ArchL","Helm_ArchR","Helm_CheekL","Helm_CheekR","Helm_FlareL","Helm_FlareR","Helm_FurrowL","Helm_FurrowR",
        "Helm_SnarlL","Helm_SnarlR","Helm_DrawL","Helm_DrawR","Helm_StrainL","Helm_StrainR","Helm_GrimaceL","Helm_GrimaceR"};
    inline static constexpr const char* Controls[Count][4]={
        {"eyeBlinkL","eyeBlinkR"},{"eyeLookLeftL","eyeLookLeftR"},{"eyeLookRightL","eyeLookRightR"},
        {"eyeLookUpL","eyeLookUpR"},{"eyeLookDownL","eyeLookDownR"},{"browDownL","browDownR"},
        {"browRaiseInL","browRaiseInR"},{"eyeSquintInnerL","eyeSquintInnerR"},{"noseWrinkleL","noseWrinkleR"},
        {"mouthPressUL","mouthPressUR","mouthPressDL","mouthPressDR"},{"jawOpen"},
        {"browRaiseOuterL"},{"browRaiseOuterR"},{"eyeCheekRaiseL"},{"eyeCheekRaiseR"},
        {"noseNostrilDilateL"},{"noseNostrilDilateR"},{"noseNasolabialDeepenL"},{"noseNasolabialDeepenR"},
        {"mouthUpperLipRaiseL"},{"mouthUpperLipRaiseR"},{"mouthLowerLipDepressL"},{"mouthLowerLipDepressR"},
        {"mouthStretchL"},{"mouthStretchR"},{"mouthCornerDepressL"},{"mouthCornerDepressR"}
    };
    struct Stimulus
    {
        float yaw=0,vertical=0,exertion=0,prepare=0,strike=0,pain=0,death=0,tension=0;
        bool focused=false;
    };
    float clock=0,breathing=0,blinkStart=2.03f,glanceAt=.41f,stress=0;
    int glances=0,blinks=0;
    float dx=0,dy=0,eyeX=0,eyeY=0;
    std::array<float,Count> value{};
    void tick(const Stimulus& drive,float dt)
    {
        if(dt<=0)return;
        clock+=dt;
        auto approach=[&](float& x,float y,float rate){x=Mix(x,y,1-std::exp(-dt*rate));};
        auto v=[&](Index i,float goal,float rate){approach(value[i],Sat(goal),rate);};
        float alive=1-drive.death;
        float danger=drive.focused?1.f:0.f;
        float toil=Sat(drive.exertion+.6f*drive.strike+.5f*drive.tension);
        approach(stress,toil,stress>toil?.64f:3.9f);
        breathing+=dt*(1.86f+stress*3.24f);
        if(clock>glanceAt)
        {
            ++glances;
            glanceAt=clock+.586f+.177f*std::cos(glances*1.88f)+.212f*std::sin(glances*2.17f);
            dx=(.305f-.246f*danger)*std::sin(glances*2.23f);
            dy=(.127f-.098f*danger)*std::cos(glances*1.452f);
        }
        float t=clock-blinkStart;
        if(t>=0&&t<=dt+.00002f&&drive.prepare+drive.strike>.14f)
        {
            blinkStart=clock+.082f;t=-1;
        }
        float blink=Ease(0,.045f,t)*(1-Ease(.068f,.196f,t));
        if(t>.22f)
        {
            ++blinks;
            blinkStart=clock+3.36f+std::sin(blinks*1.837f)*.91f+danger*.63f;
        }
        value[Blink]=Sat((std::max)(blink,drive.death)+.76f*drive.pain);
        float gazeScale=(1-.73f*value[Blink])*alive;
        approach(eyeX,Clamp(drive.yaw+dx,-.9f,.9f)*gazeScale,29);
        approach(eyeY,Clamp(drive.vertical+dy,-.8f,.8f)*gazeScale,24);
        value[Left]=Sat(-eyeX);value[Right]=Sat(eyeX);
        value[Upward]=Sat(eyeY);value[Downward]=Sat(-eyeY);
        float effort=Sat(drive.prepare*.67f+drive.strike*.61f+.43f*drive.tension);
        v(Knit,(.115f+.25f*danger+.63f*effort)*alive,13);
        v(Lift,(.09f+.8f*drive.pain)*(1-.66f*effort)*alive,19);
        v(Squint,(.12f+.14f*danger+.43f*effort+.45f*drive.pain)*(1-.95f*value[Blink])*alive,18);
        v(Sneer,(.062f*stress+.52f*drive.strike+.52f*drive.pain)*alive,17);
        v(Press,(.18f+.614f*drive.prepare+.38f*drive.tension)*(1-drive.strike)*alive,21);
        v(Exhale,((.5f-.5f*std::cos(breathing))*(.086f+.23f*stress)+drive.strike*.54f+drive.pain*.4f)*
            (1-value[Press])+.078f*drive.death,16);
        // Separate the compression before contact from the release. The near side
        // leads by a few milliseconds. A hurt response yields to the next breath.
        const float shift=Clamp(.104f*eyeX+.132f*std::sin(clock*2.31f)+.138f*drive.strike,-.29f,.29f);
        auto pair=[&](Index l,float goal,float rate,float bias)
        {
            v(l,goal*alive*(1+bias),rate*(1+bias*.67f));
            v(Index(int(l)+1),goal*alive*(1-bias),rate*(1-bias*.67f));
        };
        const float breath=.5f+.5f*std::cos(breathing+.38f);
        const float wince=drive.pain;
        const float clampJaw=1-value[Press]*.66f;
        pair(ArchL,.049f+.246f*wince+.118f*drive.prepare+.191f*value[Lift],18,-shift);
        pair(CheekL,(.066f+.281f*drive.strike+.409f*wince+.11f*drive.tension)*(1-.58f*value[Blink]),20,shift);
        pair(FlareL,.065f+(.173f+.239f*stress)*breath+.343f*drive.prepare+.126f*drive.strike,12,shift*.42f);
        pair(FurrowL,.072f+.202f*drive.prepare+.392f*drive.strike+.319f*wince,17,shift);
        pair(SnarlL,(.086f*drive.tension+.48f*drive.strike+.32f*wince)*clampJaw,25,shift);
        pair(DrawL,(.47f*value[Exhale]+.251f*drive.strike+.304f*wince)*clampJaw,19,-shift*.53f);
        pair(StrainL,.386f*drive.strike+.246f*wince+.131f*drive.tension,16,-shift);
        pair(GrimaceL,.09f*danger+.247f*drive.prepare+.511f*wince+.072f*drive.tension,21,-shift);
    }
    template<class Writer> void sendControls(Writer&& write)const
    {
        for(int i=0;i<Count;++i)
        {
            float weight=value[i]*(i==Exhale?.44f:1.f);
            for(auto* key:Controls[i])if(key)write(key,weight);
        }
    }
    template<class Reader> void loadControls(Reader&& read)
    {
        for(int i=0;i<Count;++i)
        {
            float x=0,n=0;
            for(auto* key:Controls[i])if(key){x+=read(key);++n;}
            value[i]=Sat((x/n)*(i==Exhale?1.f/.44f:1.f));
        }
    }
};
// Impact overlay with an immediate compression during the visual stop and a smaller delayed counter-rotation.
struct Reaction
{
    V incoming{};
    float strength=0,elapsed=10;
    void confirm(V impulse,float weight)
    {
        incoming=impulse.unit();strength=Clamp(weight,.18f,1.4f);elapsed=0;
    }
    void advance(float s){elapsed=(std::min)(20.f,elapsed+s);}
    float compress()const
    {
        return strength*((.21f+.79f*Ease(0,.027f,elapsed))*(1-Ease(.043f,.144f,elapsed))
            -.203f*Ease(.074f,.14f,elapsed)*(1-Ease(.151f,.249f,elapsed)));
    }
    float ache()const{return strength*(.24f+.76f*Ease(0,.038f,elapsed))*(1-Ease(.065f,.36f,elapsed));}
};
}
