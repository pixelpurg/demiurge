#pragma once
#include "Audio/Score.h"
#include <atomic>
namespace Demi
{
enum class Sound : unsigned short {
#define DE_SOUND(X) fx_##X,
#include "Audio/Briar.inl"
#undef DE_SOUND
    Silent
};
inline constexpr const char* CueNames[]={
#define DE_SOUND(X) #X,
#include "Audio/Briar.inl"
#undef DE_SOUND
};
static_assert(sizeof(CueNames)/sizeof(*CueNames)==static_cast<unsigned>(Sound::Silent));
constexpr Sound Variant(Sound a,int offset){return static_cast<Sound>(static_cast<int>(a)+offset);}

struct Cue
{
    Sound id=Sound::Silent;
    float level=.2f,pitch=1,pan=0,distance=0;
    int delay=0; // Samples. Positive offsets let the bounce follow the metal contact.
    float weight=0; // How much low end and score ducking this contact earns.
    int group=0;
};
struct MixState
{
    Chapter beat=Chapter::Glade;
    bool music=true,effects=true,paused=false,reset=false;
    float air=1,water=.25f,heat=0;
    float streamSide=.65f,fireSide=-.1f;
};

class Field
{
    struct Wave
    {
        const int16_t* data=nullptr;
        unsigned rate=0,n=0;
        float trim=1;
        float read(int i)const{return float(data[i])/32768.f;}
        float cubic(double index)const
        {
            int i=int(index);
            float t=float(index-i);
            float a=read(i?i-1:0),b=read(i),c=read(i+1),d=read(i+2);
            return b+.5f*t*(c-a+t*(2*a-5*b+4*c-d+t*(3*(b-c)+d-a)));
        }
    };
    struct Voice
    {
        const Wave* wave=nullptr;
        double position=0,speed=1;
        float left=0,right=0,filter=.9f,air=0,gain=1;
        float priority=0,reduction=0,send=0;
        int delay=0,group=0;
        bool loop=false;
        void pan(float p,float amount)
        {
            p=std::clamp(p,-.93f,.93f);
            left=amount*std::sqrt(.5f-.5f*p);
            right=amount*std::sqrt(.5f+.5f*p);
        }
        void start(const Wave& source,Cue cue,bool repeat=false)
        {
            wave=&source;
            position=0;speed=double(wave->rate)*std::clamp(cue.pitch,.45f,2.1f)/48000.;
            float distance=std::clamp(cue.distance,0.f,48.f);
            float strength=wave->trim*cue.level/(1+.017f*distance+.0021f*distance*distance);
            priority=strength+.215f*cue.weight;
            pan(cue.pan,strength);
            loop=repeat;
            delay=(std::max)(0,cue.delay);group=cue.group;
            filter=std::clamp(1.05f-.029f*distance,.22f,.988f);gain=1;air=0;
            reduction=0;send=repeat?0.f:.068f+.0052f*distance;
        }
        float next()
        {
            if(delay>0){--delay;return 0;}
            if(!wave)return 0;
            if(position>=double(wave->n-2))
            {
                if(!loop){wave=nullptr;return 0;}
                position-=wave->n-2;
            }
            float amplitude=wave->cubic(position);
            position+=speed;
            const float edge=float(wave->n-2-position);
            const float ramp=loop?800.f:77.f;
            if(edge<ramp)amplitude*=std::clamp(edge/ramp,0.f,1.f);
            if(loop&&position<ramp)amplitude*=float(position)/ramp;
            air+=filter*(amplitude-air);
            gain=(std::max)(0.f,gain-reduction);
            if(gain==0)wave=nullptr;
            return gain*air;
        }
    };
    struct Weight
    {
        float a=0,phase=0,frequency=0;
        int delay=0;
        void hit(float level,int wait)
        {
            if(a>level*.25f)return;
            a=.155f*level;phase=0;frequency=.016f;delay=wait;
        }
        float ring()
        {
            if(delay>0){--delay;return 0;}
            if(a<.00001f)return 0;
            frequency+=(.00591f-frequency)*.00161f;
            phase+=frequency;a*=.99956f;
            return std::sin(phase)*a;
        }
    };
    Wave data[static_cast<int>(Sound::Silent)]{};
    Voice heads[36]{},beds[3]{};
    Weight mass;
    float returns[2][4096]{},lp[2]{},mixFX=0,gains[3]{};
    unsigned writeCursor=0;
    // Single producer / single consumer: the game never touches a rendering voice.
    Cue pending[256]{};
    std::atomic<unsigned> read{0},write{0};
    float limit=1;
    static constexpr float guard=.84f;
    void admit(Cue q)
    {
        if(q.id==Sound::Silent)
        {
            for(auto& v:heads)if(v.wave&&(v.group==q.group||q.group<0))v.reduction=1.f/1728;
            return;
        }
        const Wave& source=data[static_cast<int>(q.id)];
        if(!source.data)return;
        auto* lowest=&heads[0];
        for(auto& head:heads)
        {
            if(!head.wave){lowest=&head;break;}
            if(head.priority*head.gain<lowest->priority*lowest->gain)lowest=&head;
        }
        if(lowest->wave&&lowest->priority*lowest->gain>q.level+q.weight*.3f)return;
        lowest->start(source,q);++plays;
        if(q.weight>.12f)
        {
            mass.hit(q.weight,q.delay);
            if(q.weight>=.49f)score.accent();
        }
    }
    void render(int16_t* out,int count,const MixState& mix)
    {
        score.mix(out,count,mix.beat,mix.music,mix.effects,mix.paused);
        if(mix.paused)return;
        float volume[3]={mix.air*.119f,mix.water*.172f,mix.heat*.139f};
        float pan[3]={-.17f,mix.streamSide,mix.fireSide};
        Voice* active[36]{};
        int n=0;
        for(auto& v:heads)if(v.wave)active[n++]=&v;
        if(n>maximum)maximum=n;
        for(int j=0;j<count;++j)
        {
            float dryL=0,dryR=0,sendL=0,sendR=0;
            for(int i=0;i<n;++i)
            {
                Voice& v=*active[i];
                float s=v.next();
                dryL+=v.left*s;dryR+=v.right*s;
                sendL+=v.left*s*v.send;sendR+=v.right*s*v.send;
            }
            for(int i=0;i<3;++i)
            {
                auto& bed=beds[i];gains[i]+=(volume[i]-gains[i])*.00014f;
                if((j&31)==0)bed.pan(pan[i],bed.wave?bed.wave->trim:0);
                float s=gains[i]*bed.next();
                dryL+=bed.left*s;dryR+=bed.right*s;
            }
            float bass=mass.ring();
            float echoes[2]={
                returns[1][(writeCursor-1621)&4095]+returns[0][(writeCursor-3559)&4095]*.56f,
                returns[0][(writeCursor-2239)&4095]+returns[1][(writeCursor-2903)&4095]*.56f
            };
            for(int i=0;i<2;++i)lp[i]+=((i?sendR:sendL)+.249f*echoes[i]-lp[i])*.427f;
            returns[0][writeCursor]=lp[0];returns[1][writeCursor]=lp[1];
            writeCursor=(writeCursor+1)&4095;
            mixFX+=((mix.effects?1.f:0.f)-mixFX)*.0045f;
            float l=(dryL+echoes[0]+bass)*mixFX+float(out[j*2])/32768.f;
            float r=(dryR+echoes[1]+bass)*mixFX+float(out[j*2+1])/32768.f;
            float peak=(std::max)(std::abs(l),std::abs(r));
            if(peak*limit>guard){limit=guard/peak;++limited;}
            else limit+=(1-limit)*.000197f;
            out[j*2]=int16_t(l*limit*32767);out[j*2+1]=int16_t(r*limit*32767);
        }
    }
public:
    int maximum=0,limited=0,plays=0;
    Conductor score;
    bool attach(const void* input,std::size_t size)
    {
        const auto* p=static_cast<const uint8_t*>(input);
        if(!p||size<12||std::memcmp(p,"DEFIELD1",8)!=0)return false;
        uint32_t count=0;std::memcpy(&count,p+8,4);p+=12;size-=12;
        if(count!=static_cast<unsigned>(Sound::Silent))return false;
        for(unsigned i=0;i<count;++i)
        {
            Wave& v=data[i];
            if(size<44||p[31]||std::strcmp(reinterpret_cast<const char*>(p),CueNames[i]))return false;
            std::memcpy(&v.rate,p+32,4);std::memcpy(&v.n,p+36,4);std::memcpy(&v.trim,p+40,4);
            p+=44;size-=44;
            if(v.n<10||v.n>48000*90||v.rate<22050||v.rate>48000||v.trim<=0||!std::isfinite(v.trim)||size<2*v.n)return false;
            v.data=reinterpret_cast<const int16_t*>(p);
            p+=2*v.n;size-=2*v.n;
        }
        int i=0;
        for(auto id:{Sound::fx_leaves,Sound::fx_brook,Sound::fx_fire})beds[i++].start(data[static_cast<int>(id)],{id},true);
        return size==0;
    }
    bool push(Cue q)
    {
        if(q.id>Sound::Silent||!std::isfinite(q.level+q.pitch+q.pan+q.distance+q.weight))return false;
        unsigned index=write.load(std::memory_order_relaxed);
        if(index-read.load(std::memory_order_acquire)>=256)return false;
        pending[index&255]=q;
        write.store(index+1,std::memory_order_release);
        return true;
    }
    void mix(int16_t* dest,int frames,const MixState& state)
    {
        unsigned end=write.load(std::memory_order_acquire),i=read.load(std::memory_order_relaxed);
        while(i!=end){admit(pending[i&255]);++i;}
        read.store(i,std::memory_order_release);
        render(dest,frames,state);
    }
};
}
