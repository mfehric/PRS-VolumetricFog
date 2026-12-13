#pragma once
#include "volumetrics/Pass.h"

// Optional host-side mixin. Scenes without one share the normal panel settings.
struct VolumetricSceneSettings
{
    VolumetricSettings fog;
    float bloomRadius = .1f;
    float bloomThreshold = 1.f;
    void SwapWith(class RendererUI& ui);
};

// Compiled in the host: always uses the host's ImGui context and allocator.
void DrawVolumetricPanel(VolumetricSettings& settings, const VolumetricStats& stats);
void CycleVolumetricMode(VolumetricSettings& settings);
