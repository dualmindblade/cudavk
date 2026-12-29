#version 450
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 colour;
layout(set = 0, binding = 0) uniform sampler2DShadow depth_tex;
layout(push_constant) uniform Push {vec2 offset;} pc;
void main() {
    vec3 depth_lookup = vec3(uv + pc.offset, 0.0625);
    colour = vec4(textureLod(depth_tex, depth_lookup, 0.0),
                  texture(depth_tex, depth_lookup), 0.0, 1.0);
}
