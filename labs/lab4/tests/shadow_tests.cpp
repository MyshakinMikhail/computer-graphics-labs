#include "shadow_scene.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
glm::vec3 project(const glm::mat4& vp, glm::vec3 point) {
    const auto clip = vp * glm::vec4(point, 1);
    return glm::vec3(clip) / clip.w;
}
bool close(float a, float b) { return std::abs(a-b) < 1e-4f; }
}
int main() try {
    lab4::ShadowScene scene;
    scene.reset();
    scene.directional_direction = {0,-1,0}; // Vertical LookAt direction needs a different up vector.
    scene.coverage = 8;
    auto& spot = scene.spots.front();
    spot.position = {2,1,4};
    spot.direction = {0,0,-1};
    spot.inner_angle = 20;
    spot.outer_angle = 45;
    const auto data = scene.shadow_uniform();
    require(data.enabled.x && data.enabled.y, "both default casters");
    const auto center = project(data.light_vp[0], {0,0,0});
    require(close(center.x,0) && close(center.y,0) && center.z > 0 && center.z < 1, "sun center");
    const auto edge = project(data.light_vp[0], {4,0,0});
    require(close(std::abs(edge.x),1), "coverage is full width in world units");
    require(project(data.light_vp[0], {0,1,0}).z < center.z, "sun blocker precedes floor");
    require(close(project(data.light_vp[1], spot.position + glm::vec3(2,0,-2)).x, 1), "spot cone edge");
    require(close(project(data.light_vp[1], spot.position + glm::vec3(0,2,-2)).y, -1), "Vulkan Y orientation");
    const auto near = project(data.light_vp[1], spot.position + glm::vec3(0,0,-0.1f));
    const auto far = project(data.light_vp[1], spot.position + glm::vec3(0,0,-60));
    require(close(near.z,0) && close(far.z,1), "Vulkan perspective depth range");
    scene.coverage *= 2;
    scene.spot_shadow = false;
    require(close(std::abs(project(scene.shadow_uniform().light_vp[0], {4,0,0}).x),0.5f), "coverage control");
    require(scene.shadow_uniform().enabled == glm::uvec4(1,0,0,0), "independent shadow switches");
    spot.direction = {};
    const auto aim = project(scene.shadow_uniform().light_vp[1], spot.position + glm::vec3(0,-1,0));
    require(close(aim.x,0) && close(aim.y,0), "zero direction fallback");
    scene.spots.clear();
    require(scene.shadow_uniform().enabled.y == 0, "no spotlight");
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
