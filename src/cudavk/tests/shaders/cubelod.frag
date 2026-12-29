#version 450
layout(binding=1) uniform samplerCube tex;
layout(location=0) in vec2 uv;
layout(location=0) out vec4 colour;
void main() {
    colour = textureLod(tex, vec3(uv, 1), floor(gl_FragCoord.x / 16.0));
}
