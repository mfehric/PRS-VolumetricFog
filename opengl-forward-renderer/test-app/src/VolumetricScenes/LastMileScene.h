#pragma once
#include "scene/Scene.h"
#include "VolumetricUI.h"
#include "core/Material.h"
#include "core/Mesh.h"
#include <memory>
#include <vector>

class LastMileScene final : public Scene, public VolumetricSceneSettings
{
public:
    bool Setup();
    void OnUpdate(float dt, IInputProvider& input) override;
    void OnPostRender() override;

private:
    std::vector<std::shared_ptr<Mesh>> m_meshes;
    std::vector<std::unique_ptr<MaterialInstance>> m_materials;
    std::shared_ptr<ShaderProgram> m_night, m_mist;
    std::unique_ptr<Mesh> m_sky, m_haze;
    MaterialInstance* m_bulb=nullptr;
    glm::vec3 m_player{};
    float m_time=0;
};
