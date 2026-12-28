#version 450

const vec3 positions[6] = vec3[6](
    // Far triangle
    vec3(-0.75, -0.5, 0.75),
    vec3( 0.25, -0.5, 0.75),
    vec3(-0.25,  0.5, 0.75),

    // Near triangle
    vec3(-0.25, -0.5, 0.25),
    vec3( 0.75, -0.5, 0.25),
    vec3( 0.25,  0.5, 0.25)
);

layout(location = 0) flat out vec3 out_color;

void main()
{
    gl_Position = vec4(positions[gl_VertexIndex], 1.0);

    out_color = gl_VertexIndex < 3
        ? vec3(1.0, 0.0, 0.0)
        : vec3(0.0, 1.0, 0.0);
}