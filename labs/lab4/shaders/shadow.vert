#version 450
layout(location = 0) in vec3 position;
layout(push_constant) uniform ShadowDraw { mat4 lightMVP; } draw;
void main() {
    gl_Position = draw.lightMVP * vec4(position, 1.0);
}
