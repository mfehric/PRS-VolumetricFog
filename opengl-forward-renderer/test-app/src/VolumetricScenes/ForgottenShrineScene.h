#pragma once

#include "scene/Scene.h"
#include "VolumetricUI.h"
#include "core/Material.h"
#include "core/Mesh.h"

class ForgottenShrineScene final : public Scene, public VolumetricSceneSettings
{
public:
    bool Setup();
    void OnPostRender() override;
    void OnUpdate(float dt, IInputProvider& input) override;

private:
    std::vector<std::shared_ptr<Mesh>> m_meshes;
    std::vector<std::unique_ptr<MaterialInstance>> m_materials;
    glm::vec3 m_player{};
    float m_time = 0;
    std::shared_ptr<ShaderProgram> m_night, m_lanterns;
    std::unique_ptr<Mesh> m_haze;
    std::vector<size_t> m_headParts;
    MaterialInstance* m_hair = nullptr;
    glm::vec3 m_headPivot{};
    glm::vec2 m_headAngles{};
    size_t m_gatePoint = 0, m_gateSpot = 0;
    MaterialInstance* m_flame = nullptr;
};
