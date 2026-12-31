#version 450

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 color;

layout(location = 0) out vec3 out_color;

layout(std140, set = 0, binding = 0) uniform Frame
{
    vec4 tint;
} frame;

layout(push_constant, std430) uniform Draw
{
    vec4 offset;
    vec4 tint;
} draw_data;

void main()
{
    gl_Position = vec4(position + draw_data.offset.xyz, 1.0);
    out_color = color * frame.tint.rgb * draw_data.tint.rgb;
}