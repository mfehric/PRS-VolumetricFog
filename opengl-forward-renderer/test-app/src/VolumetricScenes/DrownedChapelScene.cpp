#include "DrownedChapelScene.h"
#include "ChapelRuins.h"
#include "assets/AssetImporter.h"
#include "core/ShaderProgram.h"
#include "core/Texture2D.h"
#include "scene/LightBuilder.h"
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

namespace
{
using namespace chapel;

Camera entrance()
{
    Camera c;
    c.SetPosition({-.49f,1.38f,8.34f});
    c.SetTarget({.17f,1.94f,-6.5f});
    c.SetFOV(55);
    c.SetClipPlanes(.07f,105);
    return c;
}

struct Finish
{
    Surface surface;
    const char* name;
    V tint;
    float roughness;
    const char* texture=nullptr;
    V emission{0};
};

constexpr Finish finishes[] = {
    {Timber,"Black oak",{.47f,.32f,.23f},.48f,"rough_wood"},
    {Deck,"Varnish",{.53f,.29f,.14f},.23f,"wood_planks"},
    {Stone,"Rain darkened limestone",{.52f,.55f,.59f},.29f,"rock_face_03"},
    {Moss,"Lichen",{.42f,.49f,.38f},.83f,"mossy_rock"},
    {Bark,"Alder",{.34f,.37f,.43f},.86f,"bark_brown_02"},
    {Iron,"Wrought iron",{.083f,.078f,.073f},.44f},
    {Brass,"Aisle inlay",{.57f,.31f,.09f},.24f},
    {Paper,"Beeswax",{.79f,.64f,.38f},.66f},
    {Vermilion,"Wine wax",{.33f,.009f,.004f},.32f},
    {Amber,"Wick",{1,.64f,.18f},.5f,nullptr,{19,6.4f,1.2f}},
    {Red,"Votive",{1,.08f,.01f},.5f,nullptr,{14,1.1f,.13f}},
    {Maple,"Fallen leaves",{.36f,.039f,.013f},.64f}
};

void shore(Ruins& g)
{
    g.quad(Water,{-37,0,32},{37,0,32},{37,0,-36},{-37,0,-36});
    for (V axis : {X,-X,Y,-Y,Z,-Z})
    {
        V p=axis*52.f;
        V u=(std::abs(axis.y)>.5f ? Z : Y)*52.f;
        V v=glm::cross(u,axis);
        g.quad(Sky,p-u-v,p+u-v,p+u+v,p-u+v);
    }
    for (int i=0;i<160;++i)
    {
        float a=g.range(0,tau), radius=g.range(11,28);
        V p{radius*std::cos(a),-.3f,radius*std::sin(a)};
        if (std::abs(p.x)<5 && std::abs(p.z)<13) continue;
        g.rock(p,{g.range(1,4),g.range(.5f,2.7f),g.range(1,4)},Moss);
        if (p.z<-10 && std::abs(p.x)<3.5f) continue;
        float h=g.range(5,16);
        V bend=p+Y*(h*.56f)+X*g.range(-1,1);
        g.pole(Bark,p,bend,.024f*h,.012f*h);
        g.pole(Bark,bend,p+Y*h,.012f*h,.015f);
        for (int j=0;j<7;++j)
        {
            V start=glm::mix(p,bend,g.range(.52f,1.f));
            V fork=start+V{g.range(-2,2),g.range(.6f,2),g.range(-2,2)};
            g.pole(Bark,start,fork,.079f,.044f,7);
            for (float side : {-1.f,1.f})
                g.pole(Bark,fork,fork+V{side*g.range(.3f,1.7f),g.range(.4f,2.3f),.4f},.044f,.004f,6);
        }
    }
    for (int j=0;j<170;++j)
    {
        V p{g.range(-3.8f,3.8f),.006f,g.range(-6,9)};
        if (std::abs(p.x)<1.27f) continue;
        float a=g.range(0,tau);
        V u{.084f*std::cos(a),0,.084f*std::sin(a)}, v=glm::cross(Y,u)*.51f;
        g.quad(Maple,p-u,p-v,p+u,p+v);
    }
}

void finishMesh(MeshData& data,const char* name)
{
    data.name=name;
    SubMesh part;
    part.name=name;
    part.indexCount=data.IndexCount();
    part.hasTangents=true;
    data.submeshes.push_back(part);
}
}

bool DrownedChapelScene::Setup()
{
    auto shader=AssetImporter::LoadShader("assets/shaders/mesh.vert","assets/shaders/mesh.frag");
    m_night=AssetImporter::LoadShader("assets/shaders/mesh.vert","assets/shrine/night.frag");
    if (!shader || !shader->IsValid() || !m_night || !m_night->IsValid()) return false;
    SetSceneName("The Drowned Chapel");
    SetCamera(entrance());
    SetSkyboxVisible(false);
    SetClearColor({.006f,.012f,.032f,1});
    SetAmbientLight({.17f,.24f,.44f},.17f);
    auto& lights=GetLights();
    lights.Clear();
    lights.SetDirectionalLight(DirectionalLightBuilder().Name("Moon through the nave")
        .Direction({.46f,-.37f,1}).Color({.38f,.58f,1}).Intensity(1.65f)
        .CastShadow(true).ShadowResolution(2048,2048).ShadowBias(.0004f,.008f).PCFRadius(1).Build());
    fog.enabled=true;
    fog.shadows=true;
    fog.backend=VolumetricBackend::CPU;
    fog.fogColor={.17f,.29f,.51f};
    fog.ambientIntensity=.024f;
    fog.density=.032f;
    fog.anisotropy=.23f;
    fog.maxDistance=45;
    fog.width=320;
    fog.steps=96;
    bloomRadius=3.3f;
    bloomThreshold=.68f;

    Ruins g;
    g.nave();
    shore(g);
    for (const auto& flame : g.flames)
    {
        lights.AddPointLight(PointLightBuilder().Name("Votive cluster").Position(flame.position)
            .Color(flame.color).Intensity(flame.power).Radius(4.7f)
            .AttenuationCoeffs(1,.62f,1.62f).CastShadow(false).Build());
        m_power.push_back(flame.power);
    }
    finishMesh(g.batches[Sky],"Clouds");
    finishMesh(g.batches[Water],"Flood");
    m_sky=std::make_unique<Mesh>(g.batches[Sky]);
    m_water=std::make_unique<Mesh>(g.batches[Water]);

    auto pbr=std::make_shared<Material>(shader);
    auto submit=[&](std::unique_ptr<MaterialInstance> material,V origin,float scale,float yaw){
        RenderItem item;
        item.meshMulti=m_meshes.back().get();
        item.material=material.get();
        item.transform.SetTranslation(origin);
        item.transform.SetScale(V{scale});
        item.transform.SetRotation(glm::angleAxis(yaw,Y));
        item.flags.castShadow=true;
        item.flags.receiveShadow=true;
        AddObject(item);
        m_materials.push_back(std::move(material));
    };
    for (const auto& f : finishes)
    {
        auto& data=g.batches[f.surface];
        if (data.indices.empty()) continue;
        finishMesh(data,f.name);
        m_meshes.push_back(std::make_shared<Mesh>(data));
        auto material=std::make_unique<MaterialInstance>(pbr);
        material->SetName(f.name);
        material->SetVec4("u_TintColor",glm::vec4(f.tint,1));
        material->SetFloat("u_RoughnessValue",f.roughness);
        material->SetFloat("u_MetallicValue",f.surface==Brass || f.surface==Iron ? .68f : 0.f);
        material->SetVec3("u_EmissiveColor",f.emission);
        material->SetFloat("u_EmissiveStrength",1.f);
        if (f.texture)
        {
            std::string path=std::string("assets/shrine/")+f.texture;
            auto diffuse=AssetImporter::LoadTexture(path+"_diff_1k.jpg",TextureColorSpace::sRGB);
            auto normal=AssetImporter::LoadTexture(path+"_nor_gl_1k.jpg",TextureColorSpace::Linear);
            if (!diffuse || !normal) return false;
            material->SetTexture(TextureSlot::Albedo,diffuse);
            material->SetTexture(TextureSlot::Normal,normal);
            material->SetFloat("u_NormalScale",f.surface==Stone ? .37f : .71f);
        }
        submit(std::move(material),V{0},1,0);
    }

    auto place=[&](const std::string& name,V origin,float scale,float yaw,V tint){
        const auto model=AssetImporter::LoadModel("assets/shrine/models/"+name+"/"+name+".gltf");
        if (!model.IsValid() || model.materials.empty()) return false;
        const auto& maps=model.materials.front();
        auto albedo=AssetImporter::LoadTexture(maps.diffusePath,TextureColorSpace::sRGB);
        auto normal=AssetImporter::LoadTexture(maps.normalPath,TextureColorSpace::Linear);
        auto orm=AssetImporter::LoadTexture(maps.metallicRoughnessPath,TextureColorSpace::Linear);
        if (!albedo || !normal || !orm) return false;
        m_meshes.push_back(model.mesh);
        auto material=std::make_unique<MaterialInstance>(pbr);
        material->SetName(name);
        material->SetTexture(TextureSlot::Albedo,albedo);
        material->SetTexture(TextureSlot::Normal,normal);
        material->SetTexture(TextureSlot::SpecularGlossiness,orm);
        material->SetBool("u_IsPackedMetalRough",true);
        material->SetFloat("u_NormalScale",.74f);
        material->SetFloat("u_RoughnessValue",1.f);
        material->SetFloat("u_MetallicValue",0.f);
        material->SetVec4("u_TintColor",glm::vec4(tint,1));
        submit(std::move(material),origin,scale,yaw);
        return true;
    };
    return place("ghost-woman-in-white-dress",{.63f,1.027f,-4.9f},1.f,-.51f,{.69f,.74f,.81f})
        && place("red-japanese-maple",{6.7f,2.59f,-2.2f},3.42f,-.7f,{.67f,.37f,.29f})
        && place("japanese-maple-tree",{-7.3f,2.77f,-6.4f},3.87f,.4f,{.42f,.46f,.39f});
}

void DrownedChapelScene::OnUpdate(float dt,IInputProvider& input)
{
    glm::vec3 movement{};
    UpdateStandardCameraAndPlayer(dt,input,m_player,movement);
    if (!input.ShouldBlockKeyboard() && input.IsKeyPressed(GLFW_KEY_HOME))
        SetCamera(entrance());
    m_time+=dt;
    auto& points=GetLights().GetPointLights();
    for (std::size_t i=0;i<m_power.size() && i<points.size();++i)
    {
        float t=m_time+float(i)*3.17f;
        points[i].intensity=m_power[i]*(1+.051f*std::sin(7*t)+.028f*std::sin(17.3f*t));
    }
}

// Draw opaque water and sky into scene depth before the renderer integrates fog.
void DrownedChapelScene::OnPostRender()
{
    m_night->Bind();
    m_night->SetUniform("u_Model",glm::mat4(1));
    m_night->SetUniform("u_Seconds",m_time);
    m_night->SetUniform("u_Lake",true);
    m_water->DrawAll();
    m_night->SetUniform("u_Model",glm::translate(glm::mat4(1),GetCamera().GetPosition()));
    m_night->SetUniform("u_Lake",false);
    m_sky->DrawAll();
}
