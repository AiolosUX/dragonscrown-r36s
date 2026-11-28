#version 310 es
// Shader Name: frag_989d839a
precision highp float;
precision highp int;

layout(binding = 3, std140) uniform GxmRenderFragBufferBlock
{
    float back_disabled;
    float front_disabled;
    float writing_mask;
    float use_raw_image;
    mediump float res_multiplier;
    float is_srgb;
    float surface_lod;
    uint surface_mask;
} renderFragInfo;

layout(location = 1) in vec4 v_Color0;
layout(location = 0) out mediump vec4 out_color;
vec4 pa[32];
vec4 sa[32];
vec4 internals[3];
vec4 r[20];
bool p[4];
int idx[2];
vec4 outs[20];

void frag_init()
{
    if ((renderFragInfo.front_disabled != 0.0) && gl_FrontFacing)
    {
        discard;
    }
    if ((renderFragInfo.back_disabled != 0.0) && (!gl_FrontFacing))
    {
        discard;
    }
}

float pack2xF16(vec2 _137)
{
    return uintBitsToFloat(packHalf2x16(_137));
}

void primary_program()
{
    vec2 _120 = vec2(pa[0].x, pa[0].y);
    vec2 _127 = vec2(pa[0].z, pa[0].w);
    vec4 _132 = vec4(_120.x, _120.y, _127.x, _127.y);
    vec2 _148 = vec2(pack2xF16(vec2(_132.x, _132.y)), pack2xF16(vec2(_132.z, _132.w)));
    pa[0] = vec4(_148.x, _148.y, pa[0].z, pa[0].w);
}

vec2 unpack2xF16(float _81)
{
    return unpackHalf2x16(floatBitsToUint(_81));
}

void frag_output_finalize()
{
    vec2 _78 = vec2(pa[0].x, pa[0].y);
    vec2 _87 = unpack2xF16(_78.x);
    vec2 _89 = unpack2xF16(_78.y);
    out_color = vec4(_87.x, _87.y, _89.x, _89.y);
}

void main()
{
    pa[0] = v_Color0;
    frag_init();
    primary_program();
    frag_output_finalize();
}

