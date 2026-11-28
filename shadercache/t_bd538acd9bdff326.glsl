#version 310 es
// Shader Name: frag_b0a7ca0e
precision highp float;
precision highp int;

layout(binding = 1, std140) uniform fragmentDataType
{
    vec4 buffer0[1];
} fragmentData;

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

float pack2xF16(vec2 _157)
{
    return uintBitsToFloat(packHalf2x16(_157));
}

void secondary_program()
{
    vec2 _140 = vec2(sa[0].x, sa[0].y);
    vec2 _147 = vec2(sa[0].z, sa[0].w);
    vec4 _152 = vec4(_140.x, _140.y, _147.x, _147.y);
    vec2 _168 = vec2(pack2xF16(vec2(_152.x, _152.y)), pack2xF16(vec2(_152.z, _152.w)));
    sa[0] = vec4(_168.x, _168.y, sa[0].z, sa[0].w);
}

vec2 unpack2xF16(float _103)
{
    return unpackHalf2x16(floatBitsToUint(_103));
}

void primary_program()
{
    vec2 _181 = vec2(sa[0].x, sa[0].y);
    vec2 _183 = unpack2xF16(_181.x);
    vec2 _185 = unpack2xF16(_181.y);
    vec4 _190 = vec4(_183.x, _183.y, _185.x, _185.y);
    vec2 _199 = vec2(pack2xF16(vec2(_190.x, _190.y)), pack2xF16(vec2(_190.z, _190.w)));
    pa[0] = vec4(_199.x, _199.y, pa[0].z, pa[0].w);
}

void frag_output_finalize()
{
    vec2 _100 = vec2(pa[0].x, pa[0].y);
    vec2 _109 = unpack2xF16(_100.x);
    vec2 _111 = unpack2xF16(_100.y);
    out_color = vec4(_109.x, _109.y, _111.x, _111.y);
}

void main()
{
    int i = 0;
    while (i < 1)
    {
        sa[i + 0] = fragmentData.buffer0[i];
        i++;
    }
    frag_init();
    secondary_program();
    primary_program();
    frag_output_finalize();
}

