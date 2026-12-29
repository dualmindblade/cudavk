#version 450
layout(binding=1) uniform samplerCube tex;
layout(location=0) in vec2 uv;
layout(location=0) out vec4 colour;
void main() {
    colour = textureLod(tex, vec3(cos(uv.x * 6.283), sin(uv.x * 6.283), 4.0 * uv.y - 2.0), 0.0);
}
