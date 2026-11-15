#pragma once

#include <Live2DCubismCore.hpp>
#include <cstdint>
#include <string>

namespace LAppModelControls
{
    // Called by the renderer. Only this thread accesses Cubism's model buffers.
    void Attach(Live2D::Cubism::Core::csmModel* model);
    void Detach();
    void BeginFrame(Live2D::Cubism::Core::csmModel* model);
    void Apply(Live2D::Cubism::Core::csmModel* model);

    // Safe to call from UI/input threads, including from a model-loaded callback.
    std::string ReadJson();
    bool SetParameter(std::int64_t modelId, const std::string& id, float value, bool enabled);
    bool SetPartOpacity(std::int64_t modelId, const std::string& id, float value, bool enabled);
    bool Clear(std::int64_t modelId);
}
