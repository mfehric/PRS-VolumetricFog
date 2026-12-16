#pragma once

#include "ShrineHaunt.h"

namespace shrine
{
struct Placement
{
    V origin;
    float scale, yaw;
    unsigned part=0;
};

struct ModelGroup
{
    const char* name;
    V tint;
    std::vector<Placement> placements;
};

inline std::vector<ModelGroup> shrineModels(Geometry& g, std::vector<Gaze>& eyes)
{
    // This coat's median diffuse value is only 15/255 in sRGB.
    ModelGroup wolves{"black-wolf",{5.4f,5.9f,6.6f},{}};
    ModelGroup ghosts{"ghost-woman-in-white-dress",{.78f,.86f,1.f},{}};
    ModelGroup maple{"japanese-maple-tree",{.68f,.49f,.42f},{}};
    ModelGroup red{"red-japanese-maple",{.75f,.5f,.42f},{}};
    ModelGroup rocks{"rock_moss_set_02",{.68f,.73f,.79f},{}};
    ModelGroup ferns{"fern_02",{1.12f,1.58f,1.24f},{}};

    // Keep eyes and local mist in the model's coordinate system. Both source
    // meshes face +Z, with their origins above the ground at mid-height.
    auto wolf=[&](V feet,float scale,float yaw){
        // The flat patch of rock 12 lies just left of the mesh centre.
        // Align its long axis with the paws, even on a sloping shoreline.
        V ledge=feet+glm::angleAxis(yaw,Y)*(scale*V{.19f,-1.01f,.08f});
        rocks.placements.push_back({ledge,scale*1.56f,yaw,2});
        V center=feet+Y*(.686f*scale);
        wolves.placements.push_back({center,scale,yaw});
        Spirit face{g,eyes,center,scale,0,yaw};
        for (float side : {-1.f,1.f})
        {
            face.oval(Eyes,{side*.066f,.422f,.799f},{.021f,.012f,.014f},side*.22f);
            eyes.push_back({face.at(side*.066f,.422f,.815f),{},scale*.91f});
        }
    };
    wolf({-7.04f,1.66f,-18.56f},1.28f,.43f);
    wolf({-12.54f,1.65f,-10.07f},1.17f,1.23f);
    wolf({10.85f,1.56f,-15.58f},1.44f,-.76f);
    wolf({13.47f,1.88f,-4.82f},1.22f,-1.67f);
    wolf({9.19f,1.46f,2.25f},1.26f,-2.27f);

    auto ghost=[&](V feet,float scale,float yaw){
        V center=feet+Y*(.946f*scale);
        ghosts.placements.push_back({center,scale,yaw});
        Spirit face{g,eyes,center,scale,0,yaw};
        for (float side : {-1.f,1.f})
        {
            face.oval(Eyes,{side*.039f,.786f,.133f},{.013f,.008f,.007f},side*.12f);
            eyes.push_back({face.at(side*.039f,.786f,.14f),face.rotate({side*.015f,.008f,1}),scale});
        }
    };
    ghost({1.65f,.98f,3.58f},1.10f,-.57f);
    ghost({-4.13f,.45f,-7.08f},1.12f,.54f);

    // Low crowns frame the water below the procedural canopy. Bury the
    // round base of the second maple just below the soil.
    auto ground=[](float x,float z){return V{x,Forest::elevation(x,z),z};};
    auto japaneseMaple=[&](V root,float height,float yaw){
        float scale=height/1.51f;
        maple.placements.push_back({root+Y*(.74f*scale),scale,yaw});
    };
    auto redMaple=[&](V root,float height,float yaw){
        float scale=height/1.77f;
        red.placements.push_back({root+Y*(.79f*scale),scale,yaw});
    };
    japaneseMaple(ground(-5.32f,7.29f),5.48f,.85f);
    redMaple(ground(5.71f,4.7f),5.12f,-1.06f);
    japaneseMaple({5.27f,.74f,-5.11f},5.31f,-.44f);
    redMaple(ground(-10.58f,-16.46f),5.58f,2.03f);
    japaneseMaple(ground(9.97f,-21.18f),6.42f,-1.91f);
    redMaple(ground(-3.76f,-23.25f),5.85f,.14f);
    japaneseMaple(ground(15.7f,-9.63f),6.02f,1.62f);

    // Seven independent stones share one set of maps. Use low clusters
    // around the approach, then larger, partly submerged rocks at the bend.
    rocks.placements.insert(rocks.placements.end(),{
        {{-3.42f,.62f,9.36f},.92f,.8f,1}, {{3.54f,.62f,8.63f},1.04f,-.47f,4},
        {{-3.06f,.74f,7.19f},.94f,.53f,2}, {{3.76f,.81f,6.31f},.88f,1.8f,0},
        {{-3.34f,.61f,4.1f},1.17f,-1.8f,4}, {{3.21f,.59f,4.21f},1.35f,.62f,6},
        {{-5.73f,-.17f,-3.44f},1.47f,.32f,4}, {{-6.1f,-.12f,-5.2f},1.13f,1.4f,0},
        {{4.66f,-.22f,-5.51f},1.38f,2.3f,2}, {{6.19f,-.07f,-7.51f},1.91f,-.87f,6},
        {{-6.07f,.08f,-17.2f},1.57f,1.9f,5}, {{9.85f,.15f,-14.55f},1.82f,-1.8f,3},
        {{-.84f,.52f,-20.4f},1.34f,-1.f,2}, {{7.06f,.49f,-20.62f},1.69f,2.3f,4}
    });
    // One clump contains all four different fern shapes.
    ferns.placements={
        {{-3.14f,.80f,8.53f},1.16f,.73f}, {{3.04f,.79f,9.62f},1.29f,2.4f},
        {{2.99f,.78f,7.78f},.84f,-1.7f}, {{-2.94f,.83f,6.18f},1.15f,1.7f},
        {{3.05f,.83f,5.05f},1.13f,-.55f}, {{-2.78f,.79f,4.62f},1.22f,.44f},
        {{-5.93f,.77f,-3.55f},1.47f,1.52f}, {{-6.29f,.74f,-4.72f},1.18f,-1.87f},
        {{5.10f,.84f,-5.66f},1.52f,-.76f}, {{6.26f,.91f,-6.57f},1.18f,.48f},
        {{-.57f,.96f,-20.20f},1.27f,.46f}, {{6.13f,.70f,-20.06f},1.34f,-1.3f},
        {{7.46f,.75f,-20.08f},1.07f,.98f}, {{-1.34f,.59f,-20.14f},1.32f,1.07f}
    };
    return {wolves,ghosts,maple,red,rocks,ferns};
}
}
