#version 450
layout(location = 0) out vec4 colour;
void main() {
    // The following dispatch must start with a clean discard mask.
    if (gl_FragCoord.y < 31.) discard;
    colour = vec4(0.,1.,1.,0.);
}
