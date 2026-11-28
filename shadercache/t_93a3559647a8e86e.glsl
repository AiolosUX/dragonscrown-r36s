#version 310 es
// Shader Name: vert_fa8e24ac

layout(binding = 0, std140) uniform vertexDataType
{
    vec4 buffer0[4];
} vertexData;

layout(binding = 2, std140) uniform GxmRenderVertBufferBlock
{
    vec4 viewport_flip;
    float viewport_flag;
    float screen_width;
    float screen_height;
    float z_offset;
    float z_scale;
} renderVertInfo;

layout(location = 0) in vec4 aPosition;
layout(location = 1) in vec4 aTexcoord;
layout(location = 4) out vec4 v_TexCoord0;
vec4 pa[32];
vec4 sa[32];
vec4 internals[3];
vec4 r[20];
bool p[4];
int idx[2];
vec4 outs[20];

void primary_program()
{
    vec2 _161 = vec2(pa[1].x, pa[1].y);
    outs[1] = vec4(_161.x, _161.y, outs[1].z, outs[1].w);
    vec2 _179 = vec2(pa[0].x, pa[0].y);
    vec3 _190 = vec3(_179.x, _179.y, vec2(pa[0].z, pa[0].w).x);
    internals[0] = vec4(_190.x, _190.y, _190.z, internals[0].w);
    vec2 _205 = vec2(sa[3].x, sa[3].y);
    vec2 _213 = vec2(sa[3].z, sa[3].w);
    internals[1] = vec4(_205.x, _205.y, _213.x, _213.y);
    internals[1] = vec4(internals[0].x, internals[0].x, internals[0].x, internals[0].x) * sa[0] + internals[1];
    internals[1] = vec4(internals[0].y, internals[0].y, internals[0].y, internals[0].y) * sa[1] + internals[1];
    vec2 _280 = vec2(internals[0].z, internals[0].z) * vec2(sa[2].x, sa[2].y) + vec2(internals[1].x, internals[1].y);
    outs[0] = vec4(_280.x, _280.y, outs[0].z, outs[0].w);
    vec2 _306 = vec2(internals[0].z, internals[0].z) * vec2(sa[2].z, sa[2].w) + vec2(internals[1].z, internals[1].w);
    outs[0] = vec4(outs[0].x, outs[0].y, _306.x, _306.y);
}

void vert_output_finalize()
{
    if (renderVertInfo.viewport_flag < 0.5)
    {
        gl_Position = ((outs[0] * (vec4(2.0, -2.0, 2.0, 2.0) / vec4(renderVertInfo.screen_width, renderVertInfo.screen_height, 1.0, 1.0))) + vec4(-1.0, 1.0, 0.0, 0.0)) * renderVertInfo.viewport_flip;
        gl_Position.z = gl_Position.w;
    }
    else
    {
        gl_Position = outs[0] * renderVertInfo.viewport_flip;
        gl_Position.z = ((max(((gl_Position.z / gl_Position.w) * renderVertInfo.z_scale) + renderVertInfo.z_offset, 0.0) * 2.0) + (-1.0)) * gl_Position.w;
    }
    v_TexCoord0 = outs[1];
}

void main()
{
    int i = 0;
    while (i < 4)
    {
        sa[i + 0] = vertexData.buffer0[i];
        i++;
    }
    pa[0] = aPosition;
    pa[1] = aTexcoord;
    int i_1 = 0;
    while (i_1 < 20)
    {
        outs[i_1] = vec4(0.0);
        i_1++;
    }
    primary_program();
    vert_output_finalize();
}

