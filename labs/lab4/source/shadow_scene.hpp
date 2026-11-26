#pragma once
#include "scene.hpp"
#include <array>

namespace lab4 {
struct alignas(16) ShadowUniform {
    std::array<glm::mat4, 2> light_vp{glm::mat4(1), glm::mat4(1)};
    glm::uvec4 enabled{0};
};
static_assert(offsetof(ShadowUniform, enabled) == 128 && sizeof(ShadowUniform) == 144);

struct ShadowScene : lab3::Scene {
    bool sun_shadow = true, spot_shadow = true;
    float coverage = 16.0f;       // Full width and height in world units
    float constant_bias = 1.25f, slope_bias = 1.75f;
    void reset();
    ShadowUniform shadow_uniform() const;
};
} // namespace lab4
