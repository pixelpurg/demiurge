// A bounded journal of the actual last fight. Re-run the same combat code and real inputs
// in a second Fight. Neither the discarded future nor the pause controls touch the live round.
#pragma once
#include "Simulation/Fight.h"
#include <algorithm>
namespace Demi
{
class Exchange
{
public:
    // A half-second checkpoint retains the full input stream and the
    // finishing sequence without growing the previous memory budget.
    static constexpr int Hz=120,Visible=6*Hz,After=162,Lead=Hz,Interval=Hz/2;
    static_assert(Pulse::Hz==Hz);
    // The player's F2 marker remains the actual fatal contact. Reserve
    // enough tail for a last-instant choice and the full linked stroke.
    static constexpr int VictoryAfter=Hz*7;
    static constexpr int Pages=(Visible+VictoryAfter+Lead)/Interval+3;
    static constexpr int Retain=Pages*Interval;
    struct Moment
    {
        int tick=-1;
        FrameInput keys{};
        bool paused=false;
    };
    struct Strike
    {
        Notice impact{};
        float clearance=0;
    };
private:
    std::vector<RoundState> frames;
    std::vector<Moment> intent;
    std::vector<Strike> marks;
    int last=0,closing=0;
    bool suspended=false;
    static int page(int t){return (t/Interval)%Pages;}
    void note(const Notice& n,const Fight& real)
    {
        if(n.what!=Signal::Damage||n.number<=0)return;
        if(n.to!=Hero&&n.from!=Hero)return;
        marks.push_back({n,real.hero().lift});
    }
public:
    void clear(){last=closing=0;marks.clear();suspended=false;}
    void pause(){suspended=true;}
    int begin()const{return (std::max)(0,(closing?closing:last)-Visible);}
    int end()const{return last;}
    int contact()const{return closing;}
    bool ready()const{return closing>0&&last>=closing;}
    bool available()const{return !frames.empty()&&last>0;}
    int reference()const{return closing>0?closing:last;}
    size_t bytes()const{return frames.capacity()*sizeof(RoundState)+intent.capacity()*sizeof(Moment)+marks.capacity()*sizeof(Strike);}
    const std::vector<Strike>& hits()const{return marks;}
    const Strike* at(int t)const
    {
        for(auto it=marks.rbegin();it!=marks.rend();++it)
            if(it->impact.tick<=t&&it->impact.tick>=begin())return &*it;
        return nullptr;
    }
    int skip(int now,int direction)const
    {
        if(direction<0)
        {
            for(auto it=marks.rbegin();it!=marks.rend();++it)
                if(it->impact.tick<now&&it->impact.tick>=begin())return it->impact.tick;
            return begin();
        }
        for(const auto& hit:marks)if(hit.impact.tick>now&&hit.impact.tick<=end())return hit.impact.tick;
        return end();
    }
    // Called after input collection and immediately before every fixed step.
    void live(Fight& real)
    {
        const int tail=real.finale.enabled?VictoryAfter:After;
        if(real.scene==Stage::Study||(closing&&real.tick>=closing+tail)){real.step();return;}
        if(frames.empty()){frames.resize(Pages);intent.resize(Retain);marks.reserve(48);}
        const int t=real.tick;
        if(t%Interval==0)
        {
            frames[page(t)]=real;
            auto now=(closing?closing:t)-Visible-Lead;
            auto first=std::find_if(marks.begin(),marks.end(),[now](const Strike& s){return s.impact.tick>=now;});
            marks.erase(marks.begin(),first);
        }
        Moment& m=intent[t%Retain];
        m.tick=t;m.keys=real.keys;m.paused=suspended;
        suspended=false;
        const size_t from=real.events.size();
        real.step();
        last=real.tick;
        if(!closing&&real.outcome())closing=last;
        for(size_t i=from;i<real.events.size();++i)note(real.events[i],real);
    }
    bool advance(Fight& copy)const
    {
        const int t=copy.tick;
        if(t<0||t>=last||intent.empty())return false;
        const Moment& m=intent[t%Retain];
        if(m.tick!=t)return false;
        if(m.paused)copy.pause();
        copy.keys=m.keys;
        copy.step();
        return copy.tick==t+1;
    }
    bool seek(Fight& copy,int t)const
    {
        if(t<(std::max)(0,begin()-Lead)||t>last||frames.empty())return false;
        // Begin one tick before a checkpoint when possible. Include contacts on the exact destination tick.
        int before=t>0?t-1:0;
        const auto& chase=frames[page(before)];
        if(chase.tick!=before-before%Interval)return false;
        copy.restore(chase);
        while(copy.tick<t)
        {
            copy.clearEvents();
            if(!advance(copy))return false;
        }
        return true;
    }
};
}
