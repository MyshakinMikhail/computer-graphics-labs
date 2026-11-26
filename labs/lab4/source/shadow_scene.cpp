#include "shadow_scene.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

namespace lab4 {
namespace {
glm::mat4 light_view(glm::vec3 eye, glm::vec3 direction) {
    const auto up = std::abs(direction.y) > 0.98f ? glm::vec3(0,0,1) : glm::vec3(0,1,0);
    return glm::lookAt(eye, eye + direction, up);
}
}
void ShadowScene::reset() {
    *this = ShadowScene{};
    lab3::Scene::reset();
    points.clear();
    directional_direction = {-0.95f, -1.0f, 0.45f};
    directional_color = {1.0f, 0.86f, 0.66f};
    directional_intensity = 2.6f;
    ambient_intensity = 0.16f;
    spots.front() = {{-3.3f, 3.5f, 2.4f}, {3.0f, -3.5f, -2.4f},
                     {0.55f, 0.78f, 1.0f}, 115.0f, 22.0f, 36.0f, true};
    objects[1].texture.animated = false;
    objects[1].texture.emission = 0.35f;
    objects[2].material.albedo = {1.9f, 1.9f, 1.9f};
    camera.position = {4.2f, 4.6f, 7.2f};
    camera.yaw = -119.0f;
    camera.pitch = -30.0f;
}
ShadowUniform ShadowScene::shadow_uniform() const {
    ShadowUniform data;
    const auto direction = lab3::safe_direction(directional_direction);
    const float radius = std::max(coverage * 0.5f, 0.1f);
    auto ortho = glm::ortho(-radius, radius, -radius, radius, 0.1f, 60.0f);
    ortho[1][1] *= -1;
    data.light_vp[0] = ortho * light_view(-direction * 30.0f, direction);
    data.enabled.x = sun_shadow && directional_enabled;
    if (!spots.empty()) {
        const auto& spot = spots.front();
        const float outer = std::clamp(spot.outer_angle, std::clamp(spot.inner_angle, 0.5f, 85.0f), 85.0f);
        auto perspective = glm::perspective(glm::radians(2.0f * outer), 1.0f, 0.1f, 60.0f);
        perspective[1][1] *= -1;
        data.light_vp[1] = perspective * light_view(spot.position, lab3::safe_direction(spot.direction));
        data.enabled.y = spot_shadow && spot.enabled;
    }
    return data;
}
} // namespace lab4
