#version 450
void main() {
    if (gl_VertexIndex >= 3) {
        const vec2 p[] = vec2[](vec2(-1., -1.), vec2(3., -1.), vec2(-1., 3.));
        gl_Position = vec4(p[gl_VertexIndex - 3], 0.5, 1.);
    } else {
        // Exactly one distinct primitive at every pixel centre of a 64x64 target.
        vec2 xy = vec2(gl_InstanceIndex % 64, gl_InstanceIndex / 64) + vec2(0.5);
        const vec2 t[] = vec2[](vec2(-.45, -.45), vec2(.45, -.45), vec2(0., .45));
        gl_Position = vec4((xy + t[gl_VertexIndex]) / 32. - 1., 0.5, 1.);
    }
}
