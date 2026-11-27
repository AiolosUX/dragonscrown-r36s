/* SPDX-License-Identifier: GPL-2.0-or-later
 * GXM placeholders. Nothing is drawn yet: these calls hand out valid
 * objects and fill in the structures the game reads back, so start-up and
 * the frame loop can run. Shader programs are real GXP blobs from the game,
 * so their parameter tables are read with Vita3K's documented layout.
 * Phase 3 replaces this file with the GLES renderer.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hle.h"
#include "video.h"

typedef void (*DisplayCb)(const void *data);
static DisplayCb g_display_cb;

static int hle_sceGxmInitialize(const uint32_t *params)
{
    if (params)
        g_display_cb = (DisplayCb)(uintptr_t)params[2];
    video_init();
    return 0;
}

static int hle_ok(void) { return 0; }

static void *dummy_object(size_t size)
{
    void *p = calloc(1, size);
    if (!p) {
        fprintf(stderr, "[dcrt] gxm: out of memory\n");
        abort();
    }
    return p;
}

#define UNIFORM_BYTES (64 * 1024)

typedef struct {
    uint8_t vertex_uniforms[UNIFORM_BYTES];
    uint8_t fragment_uniforms[UNIFORM_BYTES];
} GxmContext;

static int hle_sceGxmCreateContext(const void *params, void **ctx)
{
    *ctx = dummy_object(sizeof(GxmContext));
    return 0;
}

static int hle_sceGxmDestroyContext(void *ctx)
{
    free(ctx);
    return 0;
}

static int hle_sceGxmReserveVertexDefaultUniformBuffer(GxmContext *ctx,
                                                       void **buf)
{
    *buf = ctx->vertex_uniforms;
    return 0;
}

static int hle_sceGxmReserveFragmentDefaultUniformBuffer(GxmContext *ctx,
                                                         void **buf)
{
    *buf = ctx->fragment_uniforms;
    return 0;
}

static int hle_sceGxmCreateRenderTarget(const void *params, void **rt)
{
    *rt = dummy_object(64);
    return 0;
}

static int hle_sceGxmSyncObjectCreate(void **obj)
{
    *obj = dummy_object(16);
    return 0;
}

static int hle_sceGxmShaderPatcherCreate(const void *params, void **sp)
{
    *sp = dummy_object(64);
    return 0;
}

static int hle_free1(void *p)
{
    free(p);
    return 0;
}

/* The shader patcher id is an opaque pointer; we use the program itself. */
static int hle_sceGxmShaderPatcherRegisterProgram(void *sp, const void *prog,
                                                  const void **id)
{
    *id = prog;
    return 0;
}

static const void *hle_sceGxmShaderPatcherGetProgramFromId(const void *id)
{
    return id;
}

typedef struct {
    const void *program;
} GxmPatchedProgram;

static int hle_sceGxmShaderPatcherCreateVertexProgram(
    void *sp, const void *id, const void *attrs, uint32_t attr_count,
    const void *streams, uint32_t stream_count, GxmPatchedProgram **out)
{
    *out = dummy_object(sizeof(GxmPatchedProgram));
    (*out)->program = id;
    return 0;
}

static int hle_sceGxmShaderPatcherCreateFragmentProgram(
    void *sp, const void *id, int output_format, int multisample,
    const void *blend, const void *vertex_program, GxmPatchedProgram **out)
{
    *out = dummy_object(sizeof(GxmPatchedProgram));
    (*out)->program = id;
    return 0;
}

static int hle_release_program(void *sp, void *prog)
{
    free(prog);
    return 0;
}

/* SceGxmProgram: parameter_count at +36, parameters_offset at +40 (bytes
 * from the start of that field). Each SceGxmProgramParameter is 16 bytes
 * with resource_index at +12. */
static uint32_t rd32(const void *p, uint32_t off)
{
    uint32_t v;
    memcpy(&v, (const uint8_t *)p + off, 4);
    return v;
}

static uint32_t hle_sceGxmProgramGetParameterCount(const void *prog)
{
    return prog ? rd32(prog, 36) : 0;
}

static const void *hle_sceGxmProgramGetParameter(const void *prog,
                                                 uint32_t index)
{
    if (!prog || index >= rd32(prog, 36))
        return NULL;
    return (const uint8_t *)prog + 40 + rd32(prog, 40) + 16u * index;
}

static uint32_t hle_sceGxmProgramParameterGetResourceIndex(const void *param)
{
    return param ? rd32(param, 12) : 0;
}

/* SceGxmTexture is 16 bytes of hardware control words. Until the renderer
 * exists we keep our own layout: format, width | height << 16, data,
 * mip count. Only our own getters read it back. */
static int texture_init(uint32_t *tex, const void *data, uint32_t format,
                        uint32_t width, uint32_t height, uint32_t mips)
{
    tex[0] = format;
    tex[1] = (width & 0xFFFF) | (height << 16);
    tex[2] = (uint32_t)(uintptr_t)data;
    tex[3] = mips;
    return 0;
}

static uint32_t hle_sceGxmTextureGetFormat(const uint32_t *tex) { return tex[0]; }
static uint32_t hle_sceGxmTextureGetWidth(const uint32_t *tex) { return tex[1] & 0xFFFF; }
static uint32_t hle_sceGxmTextureGetHeight(const uint32_t *tex) { return tex[1] >> 16; }

static int hle_sceGxmColorSurfaceInit(void *surface)
{
    memset(surface, 0, 0x30); /* sizeof(SceGxmColorSurface) */
    return 0;
}

static int hle_sceGxmDepthStencilSurfaceInit(void *surface)
{
    memset(surface, 0, 0x14); /* sizeof(SceGxmDepthStencilSurface) */
    return 0;
}

/* The game's swap callback normally runs on the display queue thread once
 * the GPU finishes. With no GPU work it can run right away. */
static int hle_sceGxmDisplayQueueAddEntry(void *old_buffer, void *new_buffer,
                                          const void *data)
{
    if (g_display_cb)
        g_display_cb(data);
    return 0;
}

const HleNamed hle_gxm_table[] = {
    HLE("SceGxm", sceGxmInitialize),
    HLE_AS("SceGxm", "sceGxmTerminate", hle_ok),
    HLE_AS("SceGxm", "sceGxmMapMemory", hle_ok),
    HLE_AS("SceGxm", "sceGxmUnmapMemory", hle_ok),
    HLE_AS("SceGxm", "sceGxmMapVertexUsseMemory", hle_ok),
    HLE_AS("SceGxm", "sceGxmUnmapVertexUsseMemory", hle_ok),
    HLE_AS("SceGxm", "sceGxmMapFragmentUsseMemory", hle_ok),
    HLE_AS("SceGxm", "sceGxmUnmapFragmentUsseMemory", hle_ok),
    HLE("SceGxm", sceGxmCreateContext),
    HLE("SceGxm", sceGxmDestroyContext),
    HLE("SceGxm", sceGxmReserveVertexDefaultUniformBuffer),
    HLE("SceGxm", sceGxmReserveFragmentDefaultUniformBuffer),
    HLE("SceGxm", sceGxmCreateRenderTarget),
    HLE_AS("SceGxm", "sceGxmDestroyRenderTarget", hle_free1),
    HLE("SceGxm", sceGxmSyncObjectCreate),
    HLE_AS("SceGxm", "sceGxmSyncObjectDestroy", hle_free1),
    HLE("SceGxm", sceGxmShaderPatcherCreate),
    HLE_AS("SceGxm", "sceGxmShaderPatcherDestroy", hle_free1),
    HLE("SceGxm", sceGxmShaderPatcherRegisterProgram),
    HLE_AS("SceGxm", "sceGxmShaderPatcherUnregisterProgram", hle_ok),
    HLE("SceGxm", sceGxmShaderPatcherGetProgramFromId),
    HLE("SceGxm", sceGxmShaderPatcherCreateVertexProgram),
    HLE("SceGxm", sceGxmShaderPatcherCreateFragmentProgram),
    HLE_AS("SceGxm", "sceGxmShaderPatcherReleaseVertexProgram", hle_release_program),
    HLE_AS("SceGxm", "sceGxmShaderPatcherReleaseFragmentProgram", hle_release_program),
    HLE("SceGxm", sceGxmProgramGetParameterCount),
    HLE("SceGxm", sceGxmProgramGetParameter),
    HLE("SceGxm", sceGxmProgramParameterGetResourceIndex),
    HLE_AS("SceGxm", "sceGxmTextureInitLinear", texture_init),
    HLE_AS("SceGxm", "sceGxmTextureInitSwizzled", texture_init),
    HLE_AS("SceGxm", "sceGxmTextureInitSwizzledArbitrary", texture_init),
    HLE_AS("SceGxm", "sceGxmTextureInitCube", texture_init),
    HLE_AS("SceGxm", "sceGxmTextureInitCubeArbitrary", texture_init),
    HLE("SceGxm", sceGxmTextureGetFormat),
    HLE("SceGxm", sceGxmTextureGetWidth),
    HLE("SceGxm", sceGxmTextureGetHeight),
    HLE("SceGxm", sceGxmColorSurfaceInit),
    HLE("SceGxm", sceGxmDepthStencilSurfaceInit),
    HLE("SceGxm", sceGxmDisplayQueueAddEntry),
    HLE_AS("SceGxm", "sceGxmDisplayQueueFinish", hle_ok),
    HLE_AS("SceGxm", "sceGxmFinish", hle_ok),
    HLE_AS("SceGxm", "sceGxmPadHeartbeat", hle_ok),
};
const unsigned hle_gxm_count = sizeof(hle_gxm_table) / sizeof(hle_gxm_table[0]);
