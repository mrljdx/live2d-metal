#pragma once

#include <algorithm>
#include <Motion/IParameterProvider.hpp>

// Kotlin supplies the current mouth amplitude independently of the render clock.
class LAppLipSyncInput final : public Csm::IParameterProvider
{
public:
    void SetValue(Csm::csmFloat32 amplitude)
    {
        _value = std::min(1.0f, std::max(0.0f, amplitude * 3.0f));
    }

    Csm::csmFloat32 GetParameter() override { return _value; }

private:
    Csm::csmFloat32 _value = 0.0f;
};
