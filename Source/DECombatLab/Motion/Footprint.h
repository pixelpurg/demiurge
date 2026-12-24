#pragma once
#include "Motion/EdgeTracks.h"

namespace Demi
{
// Take a small independent patch around the soles. Never hold a mutable map or actor
// pointer inside the worker animation graph. Coordinates are in the unscaled pose.
struct Footprint
{
    static constexpr int Wide=9,Deep=7;
    static constexpr float Stride=.375f;
    float rises[Wide][Deep]{};
    bool valid=false;
    // Giant stride lengths can cross an entire bank. Capture the original quarter
    // metre cells, preserving breaks in the surface at the stones and the ford.
    static constexpr int N=27;
    std::int16_t surface[N][N]{};
    Root basis{};
    V origin{};
    float pitch=0,reach=.245f;
    template<class Map> void profile(const Map& terrain,const Root& root,float climb=.245f)
    {
        // A wolf can straddle an entire terrace. A biped normally samples only one tread.
        reach=climb;
        basis=root;
        pitch=terrain.cell;
        origin=terrain.xy(terrain.index(root.pos))-V{pitch*(N/2),pitch*(N/2),0};
        for(int x=0;x<N;++x)
        {
            for(int y=0;y<N;++y)surface[x][y]=terrain.get(origin+V{pitch*x,pitch*y,0}).foot;
        }
        valid=true;
    }
    template<class Map> void sample(const Map& floor,const Root& root)
    {
        for(int i=0;i<Wide;++i)for(int j=0;j<Deep;++j)
        {
            V point=root.point({(i-Wide/2)*Stride,(j-Deep/2)*Stride,0});
            rises[i][j]=Clamp((floor.level(point)-root.pos.z)/root.size,-.245f,.245f);
        }
        valid=true;
    }
    float at(V p,V slope)const
    {
        if(!valid)return slope.dot(p.flat());
        if(pitch>0)
        {
            V q=(basis.point(p)-origin)/pitch;
            float a=Clamp(q.x,0.f,N-1.f),b=Clamp(q.y,0.f,N-1.f);
            int row=(std::min)(int(a),N-2),col=(std::min)(int(b),N-2);
            int h=int(surface[int(a+.5f)][int(b+.5f)]);
            auto f=[&](int i,int j)
            {
                int raw=surface[row+i][col+j];
                return float(std::abs(raw-h)<152?raw:h);
            };
            float here=Mix(Mix(f(0,0),f(0,1),b-col),Mix(f(1,0),f(1,1),b-col),a-row)/512.f;
            return Clamp((here-basis.pos.z)/basis.size,-.098f,reach);
        }
        float x=Clamp(p.x/Stride+Wide/2,0,Wide-1.f);
        float y=Clamp(p.y/Stride+Deep/2,0,Deep-1.f);
        int i=(std::min)(int(x),Wide-2),j=(std::min)(int(y),Deep-2);
        return Mix(Mix(rises[i][j],rises[i+1][j],x-i),Mix(rises[i][j+1],rises[i+1][j+1],x-i),y-j);
    }
};
}
