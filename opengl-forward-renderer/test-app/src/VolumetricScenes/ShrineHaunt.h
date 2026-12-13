#pragma once
#include "ShrineGeometry.h"

namespace shrine
{
// Longitude zero faces the path. Follow the lobed surface for the cutouts
// so their glow stays on the pumpkin when seen from the side.
inline void pumpkin(Geometry& g, V base, float r, float yaw)
{
    const V center=base+Y*(r*.77f);
    auto skin=[&](float u,float v,float offset=0.f){
        float a=u+yaw;
        float rib=.95f+.055f*std::cos(10*u);
        float radius=std::sqrt(std::max(0.f,1.f-v*v))*rib+offset;
        return center+r*V{std::sin(a)*radius,v*.79f,std::cos(a)*radius};
    };
    for(int i=0;i<60;++i)
        for(int j=-8;j<8;++j)
        {
            float u=tau*i/60, b=tau*(i+1)/60, v=j/8.f, t=(j+1)/8.f;
            // The top and bottom closing fans use one triangle per segment.
            if (j==-8) g.quad(Gourd,skin(b,t),skin(u,t),skin(u,v),skin(b,v));
            else g.quad(Gourd,skin(u,v),skin(b,v),skin(b,t),skin(u,t));
        }
    V stem=center+r*Y*.73f;
    g.pole(Bark,stem,stem+r*V{.09f,.37f,-.06f},r*.13f,r*.067f,8);
    auto slit=[&](float u,float v,float h,float b,float w,float k){
        g.quad(Ember,skin(u,v,.026f),skin(b,w,.026f),
               skin(b,w+k,.026f),skin(u,v+h,.026f));
    };
    for(int i=-14; i<14; ++i)
    {
        float u=i*.066f, b=(i+1)*.066f;
        auto smile=[](float x){return -.53f+.41f*x*x;};
        float tooth=i%4==0 ? .058f : .19f;
        slit(u,smile(u),tooth,b,smile(b),tooth);
        if (std::abs(i+.5f)>2 && std::abs(i+.5f)<11)
        {
            auto eye=[](float x){return .025f+.19f*std::abs(x);};
            auto height=[](float x){return .06f+.47f*(std::abs(x)-.13f);};
            slit(u,eye(u),height(u),b,eye(b),height(b));
        }
    }
}

// A ragged funeral robe with long sleeves, a black veil and two pinprick eyes.
inline void watcher(Geometry& g, V base, float scale, float tilt)
{
    auto at=[=](float x,float y,float z){
        float turn=-.115f*base.x;
        return base+scale*V{x*std::cos(turn)+z*std::sin(turn)+tilt*y,y,
                            z*std::cos(turn)-x*std::sin(turn)};
    };
    auto fold=[&](int j,int ring){
        float a=tau*(j%32)/32;
        constexpr float radius[]={.39f,.29f,.22f,.30f,.12f};
        constexpr float level[]={0,.46f,1.13f,1.52f,1.61f};
        float r=radius[ring]*(1+.14f*std::cos(a*9+ring*.18f));
        float y=level[ring]+(ring==0 ? .15f*std::sin(13*a) : 0.f);
        return at(r*std::sin(a),y,r*.64f*std::cos(a));
    };
    for (int i=0;i<32;++i)
        for (int h=0;h<4;++h)
            g.quad(Shroud,fold(i,h),fold(i+1,h),fold(i+1,h+1),fold(i,h+1));

    // Curved porcelain mask beneath the veil, with recessed dark sockets.
    auto oval=[&](Surface s,V center,V size){
        const int sides=size.x<.05f ? 10 : 20;
        const int rings=sides/2;
        auto point=[&](int i,int j){
            float a=tau*(i%sides)/sides, b=tau*(j/float(rings)-.5f)*.5f;
            float ring=std::cos(b);
            V p=center+size*V{std::sin(a)*ring,std::sin(b),std::cos(a)*ring};
            return at(p.x,p.y,p.z);
        };
        for(int i=0;i<sides;++i)
            for(int j=0;j<rings;++j)
            {
                V a=point(i,j), b=point(i+1,j), c=point(i+1,j+1), d=point(i,j+1);
                if(j==0) g.quad(s,c,d,a,b);
                else g.quad(s,a,b,c,d);
            }
    };
    oval(Void,{0,1.771f,-.035f},{.181f,.236f,.17f});
    oval(Paper,{0,1.757f,.092f},{.131f,.18f,.112f});
    oval(Void,{0,1.684f,.196f},{.024f,.054f,.014f});
    g.pole(Void,at(0,1.17f,-.06f),at(0,1.84f,-.043f),.204f*scale,.152f*scale,16);
    g.pole(Vermilion,at(0,1.01f,0),at(0,1.10f,0),.241f*scale,.234f*scale,24);
    g.beam(Void,at(-.159f,1.55f,.167f),at(.196f,1.07f,.149f),.041f*scale,.03f*scale);
    for (float side : {-1.f,1.f})
    {
        g.pole(Shroud,at(.25f*side,1.52f,0),at(.38f*side,.51f,.03f),.084f*scale,.134f*scale);
        g.pole(Void,at(.36f*side,.52f,.03f),at(.4f*side,.29f,.09f),.042f*scale,.019f*scale);
        oval(Void,{side*.058f,1.788f,.193f},{.043f,.026f,.012f});
        oval(Eyes,{side*.057f,1.789f,.205f},{.01f,.009f,.005f});
        for(int i=0;i<12;++i)
        {
            float x=side*(.087f+.008f*i);
            float length=.91f+.31f*std::sin(i*4.f)+.14f*side;
            g.pole(Void,at(x*.52f,1.939f,.078f),at(x*1.29f,length,.24f),
                   .023f*scale,.004f,6);
        }
    }
}

inline void haunt(Geometry& g)
{
    pumpkin(g,{2.39f,.85f,6.8f},.46f,-.38f);
    pumpkin(g,{1.89f,.85f,7.29f},.27f,-.06f);
    pumpkin(g,{-2.42f,.85f,5.27f},.39f,.32f);
    pumpkin(g,{-1.88f,.85f,5.0f},.21f,.16f);
    pumpkin(g,{1.12f,1.02f,-20.57f},.37f,.09f);
    pumpkin(g,{4.79f,1.02f,-20.58f},.29f,-.64f);
    watcher(g,{3.4f,1.04f,5.87f},1.04f,-.086f);
    watcher(g,{-4.56f,.53f,-6.8f},1.03f,.12f);
    watcher(g,{3.04f,2.53f,-23.22f},1.07f,-.054f);
}
}
