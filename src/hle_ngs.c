/* SPDX-License-Identifier: GPL-2.0-or-later
 * Silent NGS audio engine. It hands out valid handles and parameter buffers
 * so the game's audio setup succeeds, but produces no sound. Voices report
 * themselves finished as soon as they are played. A real mixer with ATRAC9
 * decoding replaces this in phase 4.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hle.h"

#define NGS_PARAM_BYTES 1024
#define NGS_MAX_MODULES 8

typedef struct {
    uint32_t state;
    uint8_t params[NGS_MAX_MODULES][NGS_PARAM_BYTES];
} NgsVoice;

typedef struct {
    uint32_t count;
    NgsVoice *voices;
} NgsRack;

/* Distinct, readable voice definition objects. The game only passes these
 * back to us. */
static uint8_t g_voicedefs[8][64];

#define VOICEDEF(fn, i) \
    static const void *hle_##fn(void) { return g_voicedefs[i]; }
VOICEDEF(sceNgsVoiceDefGetAtrac9Voice, 0)
VOICEDEF(sceNgsVoiceDefGetTemplate1, 1)
VOICEDEF(sceNgsVoiceDefGetMasterBuss, 2)
VOICEDEF(sceNgsVoiceDefGetReverbBuss, 3)
VOICEDEF(sceNgsVoiceDefGetDelayBuss, 4)
VOICEDEF(sceNgsVoiceDefGetDistortionBuss, 5)

static int hle_ok(void) { return 0; }

/* SceNgsSystemInitParams: nMaxRacks, nMaxVoices, nGranularity, nSampleRate,
 * nMaxModules. */
static int hle_sceNgsSystemGetRequiredMemorySize(const void *params,
                                                 uint32_t *size)
{
    if (params) {
        const int32_t *p = params;
        fprintf(stderr, "[dcrt] ngs: system params racks %d voices %d granularity %d rate %d modules %d\n",
                p[0], p[1], p[2], p[3], p[4]);
    }
    /* CRI Atom gives NGS a fixed work area and fails its setup if the
     * system needs more than 0x1FF0 bytes. Our system lives elsewhere, so a
     * small size is enough. */
    *size = 0x1000;
    return 0;
}

static int hle_sceNgsSystemInit(void *mem, uint32_t size, const void *params,
                                uint32_t *handle)
{
    *handle = (uint32_t)(uintptr_t)(mem ? mem : g_voicedefs);
    return 0;
}

/* SceNgsRackDescription: voice_definition, voice_count, channels_per_voice,
 * max_patches_per_input, patches_per_output, user_data. */
static int hle_sceNgsRackGetRequiredMemorySize(uint32_t sys,
                                               const int32_t *desc,
                                               uint32_t *size)
{
    /* Racks are allocated by us, not in the game's buffer; keep the game's
     * work area small like the system's. */
    *size = 0x400;
    (void)desc;
    return 0;
}

static int hle_sceNgsRackInit(uint32_t sys, const void *buffer,
                              const int32_t *desc, uint32_t *rack_handle)
{
    NgsRack *r = calloc(1, sizeof(*r));
    if (!r)
        return SCE_KERNEL_ERROR_NO_MEMORY;
    r->count = (uint32_t)(desc[1] > 0 ? desc[1] : 1);
    r->voices = calloc(r->count, sizeof(NgsVoice));
    if (!r->voices) {
        free(r);
        return SCE_KERNEL_ERROR_NO_MEMORY;
    }
    *rack_handle = (uint32_t)(uintptr_t)r;
    return 0;
}

static int hle_sceNgsRackGetVoiceHandle(uint32_t rack, uint32_t index,
                                        uint32_t *voice)
{
    NgsRack *r = (NgsRack *)(uintptr_t)rack;
    if (!r || index >= r->count)
        return 0x804A0002; /* invalid argument */
    *voice = (uint32_t)(uintptr_t)&r->voices[index];
    return 0;
}

static int hle_sceNgsRackRelease(uint32_t rack, void *callback)
{
    NgsRack *r = (NgsRack *)(uintptr_t)rack;
    if (r) {
        free(r->voices);
        free(r);
    }
    return 0;
}

/* SceNgsBufferInfo { void *data; SceSize size; } */
static int hle_sceNgsVoiceLockParams(uint32_t voice, uint32_t module,
                                     uint32_t params_id, uint32_t *buffer)
{
    NgsVoice *v = (NgsVoice *)(uintptr_t)voice;
    if (!v)
        return 0x804A0002;
    buffer[0] = (uint32_t)(uintptr_t)v->params[module % NGS_MAX_MODULES];
    buffer[1] = NGS_PARAM_BYTES;
    return 0;
}

/* SceNgsVoiceInfo: voice_state, num_modules, num_inputs, num_outputs,
 * num_patches_per_output, update_passed. State 0 = inactive. */
static int hle_sceNgsVoiceGetInfo(uint32_t voice, uint32_t *info)
{
    memset(info, 0, 24);
    info[1] = 4;
    info[3] = 1;
    info[4] = 1;
    return 0;
}

static int hle_sceNgsVoiceGetStateData(uint32_t voice, uint32_t module,
                                       void *mem, uint32_t size)
{
    memset(mem, 0, size);
    return 0;
}

static int hle_sceNgsVoiceGetParamsOutOfRange(uint32_t voice, uint32_t module,
                                              char *msg)
{
    if (msg)
        msg[0] = 0;
    return 0;
}

static int hle_sceNgsPatchCreateRouting(const void *info, uint32_t *patch)
{
    static uint32_t next = 0x10000;
    *patch = next++;
    return 0;
}

static int hle_sceNgsPatchGetInfo(uint32_t patch, void *route, void *setup)
{
    if (route)
        memset(route, 0, 16);
    return 0;
}

static int hle_sceNgsModuleGetNumPresets(uint32_t sys, uint32_t module,
                                         uint32_t *num)
{
    *num = 0;
    return 0;
}

const HleNamed hle_ngs_table[] = {
    HLE("SceNgs", sceNgsVoiceDefGetAtrac9Voice),
    HLE("SceNgs", sceNgsVoiceDefGetTemplate1),
    HLE("SceNgs", sceNgsVoiceDefGetMasterBuss),
    HLE("SceNgs", sceNgsVoiceDefGetReverbBuss),
    HLE("SceNgs", sceNgsVoiceDefGetDelayBuss),
    HLE("SceNgs", sceNgsVoiceDefGetDistortionBuss),
    HLE("SceNgs", sceNgsSystemGetRequiredMemorySize),
    HLE("SceNgs", sceNgsSystemInit),
    HLE_AS("SceNgs", "sceNgsSystemRelease", hle_ok),
    HLE_AS("SceNgs", "sceNgsSystemUpdate", hle_ok),
    HLE("SceNgs", sceNgsRackGetRequiredMemorySize),
    HLE("SceNgs", sceNgsRackInit),
    HLE("SceNgs", sceNgsRackGetVoiceHandle),
    HLE("SceNgs", sceNgsRackRelease),
    HLE("SceNgs", sceNgsVoiceLockParams),
    HLE_AS("SceNgs", "sceNgsVoiceUnlockParams", hle_ok),
    HLE("SceNgs", sceNgsVoiceGetInfo),
    HLE("SceNgs", sceNgsVoiceGetStateData),
    HLE("SceNgs", sceNgsVoiceGetParamsOutOfRange),
    HLE_AS("SceNgs", "sceNgsVoicePlay", hle_ok),
    HLE_AS("SceNgs", "sceNgsVoicePause", hle_ok),
    HLE_AS("SceNgs", "sceNgsVoiceResume", hle_ok),
    HLE_AS("SceNgs", "sceNgsVoiceKeyOff", hle_ok),
    HLE_AS("SceNgs", "sceNgsVoiceKill", hle_ok),
    HLE_AS("SceNgs", "sceNgsVoiceBypassModule", hle_ok),
    HLE_AS("SceNgs", "sceNgsVoiceSetModuleCallback", hle_ok),
    HLE_AS("SceNgs", "sceNgsVoicePatchSetVolumesMatrix", hle_ok),
    HLE("SceNgs", sceNgsPatchCreateRouting),
    HLE("SceNgs", sceNgsPatchGetInfo),
    HLE_AS("SceNgs", "sceNgsPatchRemoveRouting", hle_ok),
    HLE("SceNgs", sceNgsModuleGetNumPresets),
    HLE_AS("SceNgs", "sceNgsModuleGetPreset", hle_ok),
};
const unsigned hle_ngs_count = sizeof(hle_ngs_table) / sizeof(hle_ngs_table[0]);
