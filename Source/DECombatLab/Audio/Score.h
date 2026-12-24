#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <array>
#include <limits>
#include <cstddef>

// The six stems always share a sample cursor. Keep this class under one render-thread owner.
namespace Demi
{
enum class Chapter : unsigned {Glade, Hunt, Warden, Giant, Wings, Victory};
class Conductor
{
    static constexpr float Mixes[6][6]={
        {.915f,.97f,0,0,0,0},{.81f,.26f,1.04f,.12f,0,0},
        {.74f,.04f,.725f,1.01f,.21f,0},{.61f,0,.53f,.89f,1,.084f},
        {.51f,0,.406f,.78f,.925f,1.06f},{.027f,0,0,0,0,0}
    };
    std::array<const std::int16_t*,8> voice{};
    std::array<std::uint32_t,8> lengths{};
    std::uint64_t position=0,launch=0,requestedAt=0,fadeAt=0,cadence=0;
    float master=0,duck=0;
    Chapter lastState=Chapter::Glade,active=Chapter::Glade,awaiting=Chapter::Glade;
    bool pending=false,won=false;
    int reduction=0,duration=72000;
    std::array<float,6> from{},level{};
    static float Smooth(float x){return x*x*(3.f-2.f*x);}
    void begin(Chapter phase)
    {
        active=phase;pending=false;
        fadeAt=position;
        from=level;
        duration=phase==Chapter::Victory?22080:(phase==Chapter::Glade?137280:(phase==Chapter::Wings?94080:73920));
        if(phase==Chapter::Victory)
        {
            won=true;cadence=position+6336;
        }
    }
    void observe(Chapter state)
    {
        if(state==lastState)return;
        if(state!=Chapter::Victory&&state!=Chapter::Glade)won=false;
        lastState=state;requestedAt=position;
        awaiting=state;
        pending=active!=state;
        launch=state==Chapter::Victory?position:((position+Eighth-1)/Eighth)*Eighth;
    }
public:
    static constexpr int Rate=48000,Eighth=15000,Loop=4800000;
    static constexpr float Master=.315f;
    bool attach(const void* input,std::size_t size)
    {
        if(!input||size<40||std::memcmp(input,"ED96",4))return false;
        auto data=static_cast<const std::uint8_t*>(input);
        unsigned rate=0;std::memcpy(&rate,data+4,4);if(rate!=Rate)return false;
        std::uint32_t n[8]{};std::memcpy(n,data+8,32);
        std::size_t bytes=40;
        for(int i=0;i<8;++i)
        {
            if(i<6?n[i]!=Loop:n[i]==0||n[i]>=Rate*10)return false;
            bytes+=n[i]*4;
        }
        if(bytes!=size)return false;
        *this=Conductor();
        bytes=40;
        for(int i=0;i<8;++i)
        {
            voice[i]=reinterpret_cast<const std::int16_t*>(data+bytes);
            lengths[i]=n[i];bytes+=n[i]*4;
        }
        for(int i=0;i<6;++i)level[i]=from[i]=Mixes[0][i];
        return true;
    }
    Chapter playing()const{return active;}
    std::uint64_t cursor()const{return position;}
    float meter(int k)const{return level[k];}
    std::uint64_t onset()const{return fadeAt;}
    std::uint64_t requested()const{return requestedAt;}
    std::uint64_t flourish()const{return cadence;}
    void accent(){reduction=Rate/9;}
    // Audio callback. No allocations, no object lookups. Muting preserves phase. Pausing freezes the transport.
    void mix(std::int16_t* dst,int frames,Chapter state,bool music,bool effects,bool paused)
    {
        if(paused||!voice[0]){std::memset(dst,0,static_cast<size_t>(frames)*4);return;}
        observe(state);
        for(int frame=0;frame<frames;++frame,++position)
        {
            if(pending&&position>=launch)begin(awaiting);
            if(won&&active==Chapter::Victory&&position>=cadence+293760)begin(Chapter::Glade);
            if(won&&position>=cadence+lengths[7])won=false;
            float desired=music?Master:0.f;
            master+=(desired-master)*.000148f;
            duck+=((reduction>0?.24f:0.f)-duck)*(reduction>0?.00242f:.000103f);
            if(reduction>0)--reduction;
            int idx=int(position%Loop)*2;
            float a=0,b=0;
            const float* to=Mixes[static_cast<unsigned>(active)];
            int elapsed=int((std::min)(position-fadeAt,std::uint64_t(duration)));
            float t=Smooth(float(elapsed)/duration);
            for(int i=0;i<6;++i)
            {
                float v=elapsed==duration?to[i]:std::sqrt((1-t)*from[i]*from[i]+t*to[i]*to[i]);
                level[i]=v;
                if(v<.00001f)continue;
                a+=v*voice[i][idx];b+=v*voice[i][idx+1];
            }
            a*=master*(1-duck);b*=master*(1-duck);
            if(won&&position>=cadence)
            {
                auto ahead=position-cadence;
                for(int i=6;i<8;++i)if(ahead<lengths[i])
                {
                    float v=i==6?(effects?.562f:0.f):master*1.62f;
                    a+=v*voice[i][ahead*2];b+=v*voice[i][ahead*2+1];
                }
            }
            dst[frame*2]=static_cast<std::int16_t>(std::clamp(a,-32760.f,32760.f));
            dst[frame*2+1]=static_cast<std::int16_t>(std::clamp(b,-32760.f,32760.f));
        }
    }
};
}
