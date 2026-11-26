#pragma once
#include "scene.hpp"
#include "graphics_internal.hpp"
#if LAB_NUMBER == 4
#include "shadow_scene.hpp"
#endif
namespace lab3::renderer {
#if LAB_NUMBER == 4
using RenderScene = lab4::ShadowScene;
#else
using RenderScene = Scene;
#endif
bool initialize(const Scene& scene);
void shutdown();
void render(const graphics::internal::FrameData& frame, const RenderScene& scene);
size_t point_capacity();
size_t spot_capacity();
size_t light_limit(bool spot);
} // namespace lab3::renderer
