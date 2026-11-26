#include "application.hpp"
#include "renderer.hpp"
#include "shadow_scene.hpp"
#include <imgui.h>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>

namespace application {
namespace {
lab4::ShadowScene scene;
double last_time = -1;
bool panel_visible = true;

enum class Lights { Sun, Spot, Both };
void select_lights(Lights lights) {
    scene.directional_enabled = lights != Lights::Spot;
    scene.spots.front().enabled = lights != Lights::Sun;
}
void controls() {
    ImGui::SetNextWindowPos({16,16}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({340,0}, ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Lab 4 | Shadow mapping", &panel_visible, ImGuiWindowFlags_AlwaysAutoResize)) {
        auto& spot = scene.spots.front();
        ImGui::TextDisabled("Light sources");
        if (ImGui::RadioButton("Sun", scene.directional_enabled && !spot.enabled)) select_lights(Lights::Sun);
        ImGui::SameLine();
        if (ImGui::RadioButton("Spot", !scene.directional_enabled && spot.enabled)) select_lights(Lights::Spot);
        ImGui::SameLine();
        if (ImGui::RadioButton("Both", scene.directional_enabled && spot.enabled)) select_lights(Lights::Both);
        ImGui::SeparatorText("Shadow maps");
        ImGui::Checkbox("Sun shadow", &scene.sun_shadow);
        ImGui::SameLine();
        ImGui::Checkbox("Spot shadow", &scene.spot_shadow);
        ImGui::SliderFloat("Coverage (width)", &scene.coverage, 2, 36, "%.1f");
        ImGui::SliderFloat("Depth bias", &scene.constant_bias, 0, 12, "%.2f");
        ImGui::SliderFloat("Slope bias", &scene.slope_bias, 0, 6, "%.2f");
        if (ImGui::CollapsingHeader("Light positions")) {
            ImGui::DragFloat3("Sun direction", glm::value_ptr(scene.directional_direction), 0.02f);
            ImGui::DragFloat3("Spot position", glm::value_ptr(spot.position), 0.05f);
            ImGui::DragFloat3("Spot direction", glm::value_ptr(spot.direction), 0.02f);
            if (ImGui::SliderFloat("Spot half-angle", &spot.outer_angle, 5, 75, "%.1f deg"))
                spot.inner_angle = spot.outer_angle * 0.65f;
            if (ImGui::Button("Aim spot at center")) spot.direction = lab3::safe_direction(-spot.position);
        }
        if (ImGui::CollapsingHeader("Objects")) {
            ImGui::DragFloat3("Copper position", glm::value_ptr(scene.objects[0].position), 0.03f);
            ImGui::DragFloat3("Jade position", glm::value_ptr(scene.objects[1].position), 0.03f);
            ImGui::Checkbox("Show floor", &scene.show_floor);
        }
        ImGui::Checkbox("Rotate models", &scene.animate_objects);
        if (ImGui::Button("Reset scene")) scene.reset();
        ImGui::SameLine();
        ImGui::TextDisabled("%.0f FPS", ImGui::GetIO().Framerate);
    }
    ImGui::End();
}
void input(float dt) {
    const auto& io = ImGui::GetIO();
    if (!io.WantCaptureKeyboard) {
        if (ImGui::IsKeyPressed(ImGuiKey_Tab)) panel_visible = !panel_visible;
        if (ImGui::IsKeyPressed(ImGuiKey_1)) select_lights(Lights::Sun);
        if (ImGui::IsKeyPressed(ImGuiKey_2)) select_lights(Lights::Spot);
        if (ImGui::IsKeyPressed(ImGuiKey_3)) select_lights(Lights::Both);
        if (ImGui::IsKeyPressed(ImGuiKey_H)) scene.sun_shadow = scene.spot_shadow = !(scene.sun_shadow || scene.spot_shadow);
        glm::vec3 movement{
            float(ImGui::IsKeyDown(ImGuiKey_D)) - float(ImGui::IsKeyDown(ImGuiKey_A)),
            float(ImGui::IsKeyDown(ImGuiKey_E)) - float(ImGui::IsKeyDown(ImGuiKey_Q)),
            float(ImGui::IsKeyDown(ImGuiKey_W)) - float(ImGui::IsKeyDown(ImGuiKey_S))};
        scene.camera.move(movement, dt, io.KeyShift);
    }
    if (!io.WantCaptureMouse) {
        if (ImGui::IsMouseDown(ImGuiMouseButton_Right)) scene.camera.rotate(io.MouseDelta.x * 0.18f, io.MouseDelta.y * 0.18f);
        scene.camera.fov = std::clamp(scene.camera.fov - io.MouseWheel * 2, 20.0f, 100.0f);
    }
}
}
bool initialize() {
    scene.reset();
    ImGui::StyleColorsDark();
    ImGui::GetStyle().WindowRounding = 6;
    try {
        if (lab3::renderer::initialize(scene)) return true;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
    }
    lab3::renderer::shutdown();
    return false;
}
void shutdown() { lab3::renderer::shutdown(); }
void update(double time) {
    const float dt = last_time < 0 ? 0.0f : float(std::clamp(time - last_time, 0.0, 0.1));
    last_time = time;
    input(dt);
    if (scene.animate_objects) scene.angle = std::remainder(scene.angle + dt * scene.animation_speed, 6.2831853f);
    if (panel_visible) controls();
}
void render(const graphics::internal::FrameData& frame) { lab3::renderer::render(frame, scene); }
void exercise(unsigned frame) {
    switch (frame) {
    case 5: select_lights(Lights::Sun); break;
    case 15: scene.sun_shadow = false; break;
    case 25: select_lights(Lights::Spot); break;
    case 35: scene.spot_shadow = false; break;
    case 45:
        scene.reset();
        scene.directional_direction = {0,-1,0};
        scene.spots.front().direction = {0,0,0};
        scene.coverage = 2;
        scene.constant_bias = 0;
        scene.slope_bias = 0;
        break;
    case 60:
        scene.coverage = 36;
        scene.constant_bias = 12;
        scene.slope_bias = 6;
        scene.show_floor = false;
        break;
    case 75:
        scene.reset();
        scene.objects[0].position.x += 1;
        scene.spots.front().position.z -= 2;
        scene.spots.front().outer_angle = 55;
        scene.animate_objects = true;
        break;
    case 95: scene.reset(); break;
    }
}
} // namespace application
