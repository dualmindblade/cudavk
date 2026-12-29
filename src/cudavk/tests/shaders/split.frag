#version 450
layout(location = 0) flat in uint payload;
layout(location = 0) out vec4 colour;
void main() {
    colour = vec4(payload == 0x7fc01234u ? 1. : 0.,
                  payload == 0x80000001u ? 1. : 0., 1., 1.);
}
