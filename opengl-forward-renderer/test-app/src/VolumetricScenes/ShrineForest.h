#pragma once
#include "ShrineGeometry.h"

namespace shrine
{
class Forest
{
    Geometry& g;
    std::vector<V> trunks;
    static constexpr unsigned sides=12;

    void foliage(V center, float size, Surface s)
    {
        // Overlapping sprays with gaps for the shadowed moonlight.
        for (int i=0;i<22;++i)
        {
            float a=g.range(0,tau);
            V dir{std::cos(a),g.range(-.45f,.25f),std::sin(a)};
            V side=glm::cross(dir,Y);
            V p=center+size*V{g.range(-.37f,.37f),g.range(-.31f,.28f),g.range(-.37f,.37f)};
            V end=p+dir*(size*g.range(.45f,1.25f));
            V w=side*(size*g.range(.055f,.2f));
            V mid=glm::mix(p,end,.44f);
            g.quad(s,p,mid-w,end,mid+w);
            g.quad(s,p,mid+w,end,mid-w);
        }
    }

    // The rings stay horizontal even where the trunk bends. Each junction
    // shares vertices and UVs with both neighbouring sections.
    void trunkRing(V center, float radius, float v, bool first)
    {
        auto& m = g.batches[Bark];
        for (unsigned j=0; j<=sides; ++j)
        {
            float a=tau*(j%sides)/sides;
            V n{std::cos(a),0,-std::sin(a)};
            V tangent=glm::cross(Y,n);
            auto i=m.VertexCount();
            m.vertices.push_back({center+radius*n,n,{float(j)/sides,v},{tangent,1}});
            if (first || j==0) continue;
            auto b=i-(sides+1);
            m.indices.insert(m.indices.end(), {b-1,b,i,b-1,i,i-1});
        }
    }

    void tree(V p, float height, bool maple, bool bare)
    {
        trunks.push_back(p);
        const float r=height*g.range(.015f,.032f);
        V lean{g.range(-1.2f,1.2f),0,g.range(-.85f,.85f)};
        // Finish the rings in one contiguous run after generating all branches.
        // Both use the bark batch, so interleaving them would break the indexing.
        std::array<V,9> centers;
        float start=g.range(0,tau);
        for(int i=0;i<9;++i)
        {
            float t=(i+1)/9.f;
            V tip=p+height*t*Y+lean*t+V{g.range(-.24f,.24f),0,g.range(-.23f,.23f)};
            centers[i]=tip;
            if (i<2 || (p.z>3 && i<4)) continue;
            for(int j=0;j<2;++j)
            {
                float a=start+(2*i+j)*2.4f;
                float length=height*g.range(.18f,.31f)*(1.24f-.59f*t);
                V dir{std::cos(a),g.range(.08f,.66f),std::sin(a)};
                V joint=tip+dir*length*.58f;
                V along=glm::normalize(dir);
                g.pole(Bark,tip-along*(r*.12f),joint+along*(r*.12f),r*(.4f-.27f*t),r*.14f,7);
                for(float sign : {-1.f,1.f})
                {
                    V end=joint+length*(dir*.46f+glm::cross(Y,dir)*sign*.29f+Y*g.range(-.19f,.34f));
                    g.pole(Bark,joint-glm::normalize(end-joint)*(r*.12f),end,r*.14f,.008f,6);
                    if(!bare) foliage(end,length*.58f,maple ? Maple : Needles);
                    else g.pole(Bark,end,end+Y*(length*.35f)+dir*.28f,.026f,.004f,4);
                }
            }
        }
        // Sink a single flared base into the slope, including on rocky islands.
        trunkRing(p-Y*1.6f,1.27f*r,-.8f,true);
        trunkRing(p,1.24f*r,0,false);
        for (unsigned i=0; i<centers.size(); ++i)
            trunkRing(centers[i],r*(1.12f-(i+1)*.119f),height*(i+1)/18.f,false);
        auto& m=g.batches[Bark];
        auto base=m.VertexCount()-(sides+1);
        for (unsigned j=1;j+1<sides;++j)
            m.indices.insert(m.indices.end(),{base,base+j,base+j+1});
    }

    static float elevation(float x, float z)
    {
        float d=std::sqrt(x*x+(z+8)*(z+8));
        float h = -.95f+glm::clamp((d-10.2f)*.58f,0.f,1.72f)
            +std::max(d-13,0.f)*(.19f+.085f*std::sin(x*.45f)+.08f*std::cos(z*.58f))
            +.27f*std::sin(.95f*x)*std::cos(.74f*z);
        // Keep the shore below the approach stones and the stairs.
        if (z>2 && z<16 && std::abs(x)<5) return std::min(h,.68f);
        if (z<-19 && z>-29 && std::abs(x-3)<5) return std::min(h,.72f);
        return h;
    }

public:
    explicit Forest(Geometry& geometry) : g(geometry) {}

    // Place a silhouette beside the nearest actual trunk, even when the
    // random distribution produces slightly different trees on another host.
    V besideTree(float x,float z,float side) const
    {
        V p{x,0,z};
        float best=1.e9f;
        for (V trunk : trunks)
        {
            float dx=trunk.x-x,dz=trunk.z-z;
            float distance=dx*dx+dz*dz;
            if (distance<best)
            {
                best=distance;
                p=trunk;
            }
        }
        V towardBridge=glm::normalize(V{-p.x,0,-6.f-p.z});
        p+=side*.91f*glm::cross(Y,towardBridge)-.23f*towardBridge;
        p.y=elevation(p.x,p.z)-.34f;
        return p;
    }

    void build()
    {
        auto ground=[](float x,float z){return V{x,elevation(x,z),z};};
        for(int i=-38;i<38;++i)
            for(int j=-46;j<30;++j)
                g.quad(Moss,ground(i,j),ground(i,j+1),ground(i+1,j+1),ground(i+1,j));

        for(int i=0;i<110;++i)
        {
            float a=tau*i/110.f, r=g.range(11.4f,14.3f);
            float x=r*std::cos(a), z=r*std::sin(a)-8;
            if (std::abs(x)<5.f) continue;
            g.rock(ground(x,z),{g.range(.5f,2),g.range(.5f,1.8f),g.range(.51f,1.6f)},i%3 ? Moss : Stone);
        }

        for(int i=0;i<82;++i)
        {
            float a=tau*i/82, r=g.range(13.2f,30.f);
            float x=r*std::cos(a), z=r*std::sin(a)-8;
            if ((z>0 && std::abs(x)<6) || (z<0 && std::abs(x-3)<5.5f && z>-31)) continue;
            // Break the high canopy above the lake to let in shafts of moonlight.
            bool clearing = z < -17 && std::abs(x - 7.f) < 4.7f;
            tree(ground(x,z),clearing ? g.range(7,10) : g.range(10,21),i%9==0,i%5==0);
        }
        // Frame the foreground, leaving a clear view across the water.
        for(float side : {-1.f,1.f})
        {
            tree(ground(side*5.6f,5.8f),12.4f,side>0,false);
            tree(ground(side*6.8f,3.2f),9.6f,false,true);
            for(int j=0;j<26;++j)
            {
                V p=ground(side*g.range(3.4f,6.5f),g.range(3.2f,10));
                if (p.z<7.6f) g.rock(p,{g.range(.35f,.84f),g.range(.25f,.68f),.74f},Moss);
            }
        }
        // Outcrop by the bend, with a maple leaning over the lake.
        g.rock({6,-.21f,-6},{2.18f,1.38f,2.34f},Moss);
        tree({6,.78f,-6},10.25f,true,false);
        g.rock({-7,-.26f,-4},{2.28f,1.24f,1.9f},Stone);
        tree({-7,.5f,-4},11.8f,false,true);
    }
};
}
