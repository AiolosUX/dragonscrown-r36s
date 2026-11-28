#version 310 es
// Shader Name: vert_0f4c3f6b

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
layout(location = 1) in vec4 aColor;
layout(location = 1) out vec4 v_Color0;
vec4 pa[32];
vec4 sa[32];
vec4 internals[3];
vec4 r[20];
bool p[4];
int idx[2];
vec4 outs[20];

void primary_program()
{
    vec2 _163 = vec2(pa[1].x, pa[1].y);
    outs[1] = vec4(_163.x, _163.y, outs[1].z, outs[1].w);
    vec2 _174 = vec2(pa[1].z, pa[1].w);
    outs[1] = vec4(outs[1].x, outs[1].y, _174.x, _174.y);
    vec2 _192 = vec2(pa[0].x, pa[0].y);
    vec3 _203 = vec3(_192.x, _192.y, vec2(pa[0].z, pa[0].w).x);
    internals[0] = vec4(_203.x, _203.y, _203.z, internals[0].w);
    vec2 _218 = vec2(sa[3].x, sa[3].y);
    vec2 _226 = vec2(sa[3].z, sa[3].w);
    internals[1] = vec4(_218.x, _218.y, _226.x, _226.y);
    internals[1] = vec4(internals[0].x, internals[0].x, internals[0].x, internals[0].x) * sa[0] + internals[1];
    internals[1] = vec4(internals[0].y, internals[0].y, internals[0].y, internals[0].y) * sa[1] + internals[1];
    vec2 _293 = vec2(internals[0].z, internals[0].z) * vec2(sa[2].x, sa[2].y) + vec2(internals[1].x, internals[1].y);
    outs[0] = vec4(_293.x, _293.y, outs[0].z, outs[0].w);
    vec2 _319 = vec2(internals[0].z, internals[0].z) * vec2(sa[2].z, sa[2].w) + vec2(internals[1].z, internals[1].w);
    outs[0] = vec4(outs[0].x, outs[0].y, _319.x, _319.y);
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
    v_Color0 = clamp(outs[1], vec4(0.0), vec4(1.0));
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
    pa[1] = aColor;
    int i_1 = 0;
    while (i_1 < 20)
    {
        outs[i_1] = vec4(0.0);
        i_1++;
    }
    primary_program();
    vert_output_finalize();
}

