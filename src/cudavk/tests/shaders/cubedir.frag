#version 450
layout(binding=1) uniform samplerCube tex;
layout(location=0) in vec2 uv;
layout(location=0) out vec4 colour;
void main() {
    colour = texture(tex, vec3(2.0 * uv - 1.0, .35));
}
