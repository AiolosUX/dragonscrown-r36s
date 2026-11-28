#version 310 es
// Shader Name: frag_a0cb639e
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

layout(binding = 0) uniform mediump sampler2D fragTex_tex;

layout(location = 4) in vec4 v_TexCoord0;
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

float pack2xF16(vec2 _119)
{
    return uintBitsToFloat(packHalf2x16(_119));
}

void primary_program()
{
}

vec2 unpack2xF16(float _87)
{
    return unpackHalf2x16(floatBitsToUint(_87));
}

void frag_output_finalize()
{
    vec2 _84 = vec2(pa[0].x, pa[0].y);
    vec2 _93 = unpack2xF16(_84.x);
    vec2 _95 = unpack2xF16(_84.y);
    out_color = vec4(_93.x, _93.y, _95.x, _95.y);
}

void main()
{
    frag_init();
    mediump vec4 _114 = texture(fragTex_tex, v_TexCoord0.xy);
    vec2 _130 = vec2(pack2xF16(vec2(_114.x, _114.y)), pack2xF16(vec2(_114.z, _114.w)));
    pa[0] = vec4(_130.x, _130.y, pa[0].z, pa[0].w);
    primary_program();
    frag_output_finalize();
}

