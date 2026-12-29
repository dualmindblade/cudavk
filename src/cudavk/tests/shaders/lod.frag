#version 450
layout(binding=1) uniform sampler2D tex;
layout(location=0) in vec2 uv;
layout(location=0) out vec4 colour;
void main() {
    colour = textureLod(tex, uv, floor(gl_FragCoord.x / 16.0));
}
