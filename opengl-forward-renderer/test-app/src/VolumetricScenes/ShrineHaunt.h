#pragma once
#include "ShrineGeometry.h"
#include "ShrineForest.h"
#include <glm/gtc/quaternion.hpp>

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

// Smooth indexed rings for the robe, mask, hair and forest silhouettes.
// The surface wraps horizontally and runs from hem to collar vertically.
template<class Sample>
void drape(Geometry& g, Surface s, int sides, int rows, Sample sample)
{
    auto& m=g.batches[s];
    const auto first=m.VertexCount();
    auto point=[&](int i,int j){
        return sample(tau*((i+sides)%sides)/sides,float(glm::clamp(j,0,rows))/rows);
    };
    for (int j=0;j<=rows;++j)
        for (int i=0;i<=sides;++i)
        {
            V u=point(i+1,j)-point(i-1,j);
            V v=point(i,j+1)-point(i,j-1);
            V n=glm::normalize(glm::cross(u,v));
            m.vertices.push_back({point(i,j),n,{float(i)/sides,float(j)/rows},{glm::normalize(u),1}});
            if (i==0 || j==0) continue;
            auto k=first+j*(sides+1)+i;
            auto b=k-(sides+1);
            m.indices.insert(m.indices.end(),{b-1,b,k,b-1,k,k-1});
        }
}

struct Gaze
{
    V origin, direction;
    float scale;
    bool followsHead=false;
};

struct Spirit
{
    Geometry& g;
    std::vector<Gaze>& eyes;
    V base;
    float scale, tilt, yaw;

    V rotate(V p) const
    {
        return {p.x*std::cos(yaw)+p.z*std::sin(yaw),p.y,p.z*std::cos(yaw)-p.x*std::sin(yaw)};
    }

    V at(float x,float y,float z) const { return base+scale*rotate({x+tilt*y,y,z}); }

    void oval(Surface s,V center,V size,float slant=0,int segments=16)
    {
        drape(g,s,segments,segments/2,[&](float a,float t){
            float b=(t-.5f)*3.14f;
            V p=size*V{std::sin(a)*std::cos(b),std::sin(b),std::cos(a)*std::cos(b)};
            return at(center.x+p.x,center.y+p.y+slant*p.x,center.z+p.z);
        });
    }

    void robe()
    {
        auto cloth=[&](float a,float t){
            float wave=std::cos(11*a+.7f*std::sin(5*t));
            float hem=(.13f*std::sin(7*a)+.061f*std::cos(19*a))*(1-t)*(1-t);
            float waist=.214f+.205f*std::pow(1-t,2.f)+.086f*std::exp(-80*(t-.91f)*(t-.91f));
            float r=(waist+.031f*wave*(1.2f-t))*(1-.55f*glm::smoothstep(.92f,1.f,t));
            return at(r*std::sin(a)+.041f*std::sin(t*6),1.61f*t+hem,
                      r*.67f*std::cos(a)-.15f*(1-t)*(1-t));
        };
        drape(g,Shroud,96,36,cloth);
        drape(g,Vermilion,64,6,[&](float a,float t){
            return at(.254f*std::sin(a)-.030f, .97f+t*.158f+.016f*std::sin(2*a),
                      .187f*std::cos(a)-.017f);
        });
        oval(Paper,{0,1.588f,.055f},{.081f,.1f,.087f});
        for (float side : {-1.f,1.f})
        {
            // Crossed lapels and a pair of broad, fluted hanging sleeves.
            auto lapel=[&](float t){
                return at(side*(.103f-.256f*t),1.60f-.484f*t,
                          .123f+.092f*std::sin(3.02f*std::pow(t,.68f))+side*.012f);
            };
            for(int i=0;i<10;++i)
            {
                V l=lapel(i*.1f),r=lapel((i+1)*.1f);
                g.beam(Void,l,r,scale*.052f,scale*.018f);
                V seam=rotate({.013f*side,0,.011f})*scale;
                g.pole(Vermilion,l+seam,r+seam,scale*.006f,scale*.006f,6);
            }
            auto sleeve=[&](float a,float t){
                float r=.085f+.069f*(1-t)+.014f*std::cos(11*a+.7f*std::sin(5*t));
                return at(side*(.37f-.16f*t*t)+r*std::sin(a),
                          .56f+.97f*t+(.088f*std::cos(a)+.03f*std::cos(5*a))*(1-t),
                          .074f*(1-t)+r*1.13f*std::cos(a));
            };
            drape(g,Shroud,48,22,sleeve);
            oval(Shroud,{side*.21f,1.49f,0},{.101f,.066f,.105f});
            oval(Void,{side*.37f,.595f,.074f},{.14f,.063f,.146f});
            oval(Paper,{side*.375f,.495f,.117f},{.038f,.084f,.027f});
            for(int i=0;i<5;++i)
            {
                float x=side*(.344f+.015f*i);
                V a=at(x,.469f,.128f), b=at(x,.404f+.012f*std::abs(i-2),.15f);
                g.pole(Paper,a,b,.009f*scale,.006f*scale,7);
                g.pole(Void,b,b+rotate({-side*.007f,-.043f,.016f})*scale,.006f*scale,0,7);
            }
        }
        g.pole(Brass,at(-.095f,1.05f,.17f),at(.057f,1.05f,.17f),.008f*scale,.008f*scale,8);
        oval(Brass,{-.029f,1.05f,.18f},{.032f,.032f,.012f});
    }

    void head(Geometry& hair, bool tracking=false)
    {
        // Taper the chin and pull the surface back around the eye sockets.
        oval(Void,{0,1.773f,-.023f},{.175f,.234f,.179f},0,40);
        drape(g,Paper,64,40,[&](float a,float t){
            float b=(t-.5f)*3.14f;
            float y=std::sin(b), x=std::sin(a)*std::cos(b);
            float dx=std::abs(x)-.425f,dy=y-.166f;
            float recess=.02f*std::exp(-19*dx*dx-44*dy*dy);
            return at(.144f*x*(1+.24f*std::min(0.f,y)),1.756f+.184f*y,
                      .078f+.139f*std::cos(a)*std::cos(b)-recess);
        });
        oval(Paper,{0,1.761f,.211f},{.018f,.039f,.023f});
        oval(Void,{0,1.683f,.202f},{.032f,.055f,.017f},0,28);
        for (int i=-2;i<=2;++i)
            g.pole(Paper,at(.01f*i,1.723f,.216f),at(.009f*i,1.712f,.218f),
                   .004f*scale,.002f*scale,6);

        // A curtain of hair behind the neck, then individual tapered locks.
        drape(hair,Void,40,14,[&](float a,float t){
            float r=.192f-.035f*t;
            return at(r*std::sin(a),.86f+.99f*t+.12f*(1-t)*std::sin(13*a),
                      -.092f+r*.58f*std::cos(a));
        });
        for (float side : {-1.f,1.f})
        {
            for (int i=0;i<14;++i)
            {
                float end=.76f+.28f*std::sin(4*i+side)+.11f*side;
                drape(hair,Void,7,16,[&](float a,float t){
                    float y=glm::mix(end,1.964f,t);
                    float spread=glm::smoothstep(1.75f,1.964f,y);
                    float r=.002f+.021f*std::sqrt(t);
                    float x=.122f+.006f*i+.032f*(1-t)+.018f*std::sin(10*t+i*.7f);
                    float z=.19f+.057f*std::cos(i*2.f)+.018f*std::sin(12*t);
                    // Bury the upper ends inside the scalp.
                    return at(side*glm::mix(x,.035f,spread)+r*std::sin(a),y,
                              glm::mix(z,.023f,spread)+r*std::cos(a));
                });
            }
            oval(Void,{side*.061f,1.789f,.192f},{.047f,.023f,.016f},side*.19f,24);
            for (int i=0;i<2;++i)
            {
                float x=side*(.054f+.019f*i);
                V a=at(x,1.784f,.204f),b=at(x,1.747f,.202f);
                g.pole(Void,a,b,.004f*scale,.005f*scale,6);
                g.pole(Void,b,at(x,1.66f+.03f*i,.179f),.005f*scale,.0006f*scale,6);
            }
            oval(Eyes,{side*.059f,1.789f,.209f},{.016f,.012f,.008f},side*.19f);
            eyes.push_back({at(side*.059f,1.789f,.215f),rotate({side*.015f,.008f,1}),scale,tracking});
        }
    }
};

// Long-eared woodland spirits. The dark necks disappear into rocks and brush.
inline void forestSpirit(Geometry& g, std::vector<Gaze>& eyes, V base,float scale)
{
    float yaw=std::atan2(-base.x,-6.f-base.z);
    Spirit fox{g,eyes,base,scale,0,yaw};
    auto at=[&](float x,float y,float z){return fox.at(x,y,z);};
    fox.oval(Void,{0,.66f,-.36f},{.47f,1.19f,.49f});
    fox.oval(Void,{0,1.57f,-.1f},{.305f,.66f,.32f});
    fox.oval(Void,{0,2,0},{.39f,.362f,.34f});
    fox.oval(Void,{0,1.86f,.30f},{.18f,.156f,.275f});
    for (float side : {-1.f,1.f})
    {
        V tip=at(side*.44f,2.78f,-.07f);
        g.pole(Void,at(side*.23f,2.15f,0),tip,.163f*scale,0,7);
        for(int i=0;i<4;++i)
            g.pole(Void,at(side*.23f,2.06f-i*.116f,0),at(side*(.54f-.04f*i),1.95f-i*.18f,-.12f),
                   .148f*scale,0,6);
        fox.oval(Eyes,{side*.162f,2.035f,.308f},{.061f,.025f,.022f},side*.34f);
        eyes.push_back({at(side*.162f,2.035f,.329f),{},scale*1.5f});
    }
}

// Work relative to the original pose so a distant camera leaves the
// silhouette unchanged. Positive pitch around X looks down from the stairs.
constexpr V doorway{3.04f,2.53f,-23.22f};
constexpr float restYaw=-.115f*doorway.x;

inline glm::vec2 followCamera(glm::vec2 angles,V toCamera,float dt)
{
    V local=glm::angleAxis(-restYaw,Y)*toCamera;
    float horizontal=std::hypot(local.x,local.z);
    glm::vec2 target{};
    if (horizontal>.001f)
    {
        float yaw=std::atan2(local.x,local.z);
        float pitch=std::atan2(-local.y,horizontal);
        float weight=(1-glm::smoothstep(8.f,12.f,glm::length(local)))
                    *(1-glm::smoothstep(glm::radians(98.f),glm::radians(138.f),std::abs(yaw)))
                    *glm::smoothstep(.05f,.35f,horizontal);
        target=weight*glm::clamp(glm::vec2{yaw,pitch},-glm::radians(glm::vec2{78,28}),
                                                      glm::radians(glm::vec2{78,28}));
    }
    // Ease into a glance and bound the angular speed during a quick strafe.
    auto step=(target-angles)*(1-std::exp(-5.f*dt));
    float limit=glm::radians(110.f)*dt;
    return angles+glm::clamp(step,-limit,limit);
}

inline V haunt(Geometry& g, const Forest& forest, Geometry& head, Geometry& hair,
               std::vector<Gaze>& eyes)
{
    pumpkin(g,{2.39f,.85f,6.8f},.46f,-.38f);
    pumpkin(g,{1.89f,.85f,7.29f},.27f,-.06f);
    pumpkin(g,{-2.42f,.85f,5.27f},.39f,.32f);
    pumpkin(g,{-1.88f,.85f,5.0f},.21f,.16f);
    pumpkin(g,{1.12f,1.02f,-20.57f},.37f,.09f);
    pumpkin(g,{4.79f,1.02f,-20.58f},.29f,-.64f);
    auto watcher=[&](V base,float scale,float tilt){
        Spirit ghost{g,eyes,base,scale,tilt,-.115f*base.x};
        ghost.robe();
        ghost.head(g);
    };
    watcher({3.4f,1.04f,5.87f},1.04f,-.086f);
    watcher({-4.56f,.53f,-6.8f},1.03f,.12f);
    Spirit guard{g,eyes,doorway,1.07f,-.054f,restYaw};
    guard.robe();
    Spirit{head,eyes,guard.base,guard.scale,guard.tilt,guard.yaw}.head(hair,true);

    forestSpirit(g,eyes,{-7.6f,.59f,-19.5f},1.12f);
    forestSpirit(g,eyes,{-13.9f,.61f,-10.4f},.91f);
    forestSpirit(g,eyes,{11.9f,.58f,-16.5f},1.28f);
    forestSpirit(g,eyes,{14.5f,.93f,-4.7f},.86f);
    forestSpirit(g,eyes,{9.3f,.67f,2.2f},1.08f);

    // Lower profiles in the second row of trees leave just the eyes above
    // the brush when seen from the bridge.
    auto distant=[&](float x,float z,float side,float scale){
        forestSpirit(g,eyes,forest.besideTree(x,z,side),scale);
    };
    distant(-20,-25,-1,.91f);
    distant(-12,-22, 1,.80f);
    distant(-6,-28, 1,.93f);
    distant(13,-29,-1,.84f);
    distant(20,-24, 1,.90f);
    distant(24,-20,-1,.78f);
    distant(-21,-11, 1,.83f);
    distant(-18,-5,-1,.95f);
    distant(22,-15, 1,.84f);
    distant(20,-5,-1,.91f);
    return guard.at(0,1.735f,0);
}
}
