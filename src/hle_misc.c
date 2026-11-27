/* SPDX-License-Identifier: GPL-2.0-or-later
 * Small system libraries: sysmodule, controller, power, clock, display,
 * app manager.
 */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "hle.h"
#include "video.h"
#include "gxm/gxm.h"

static int hle_ok(void) { return 0; }

/* ---- controller -------------------------------------------------------- */

/* SceCtrlData is 0x20 bytes: timeStamp u64, buttons u32, lx ly rx ry. */
static int hle_sceCtrlReadBufferPositive(int port, uint8_t *pad, int count)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    uint64_t stamp = (uint64_t)ts.tv_sec * 1000000u + ts.tv_nsec / 1000u;
    VideoPad st;
    video_read_pad(&st);
    for (int i = 0; i < count; i++) {
        uint8_t *d = pad + 0x20 * i;
        memset(d, 0, 0x20);
        memcpy(d, &stamp, 8);
        memcpy(d + 8, &st.buttons, 4);
        d[12] = st.lx;
        d[13] = st.ly;
        d[14] = st.rx;
        d[15] = st.ry;
    }
    return count;
}

static int hle_sceCtrlSetSamplingMode(int mode) { return 0; }

/* ---- clock ------------------------------------------------------------- */

/* Vita ticks are microseconds since 0001-01-01 UTC. */
#define UNIX_EPOCH_TICKS 62135596800000000ULL

static int hle_sceRtcGetCurrentTick(uint64_t *tick)
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    *tick = UNIX_EPOCH_TICKS + (uint64_t)ts.tv_sec * 1000000u +
            (uint64_t)ts.tv_nsec / 1000u;
    return 0;
}

static int hle_sceRtcGetCurrentClockLocalTime(uint16_t *dt)
{
    struct timespec ts;
    struct tm tm;
    clock_gettime(CLOCK_REALTIME, &ts);
    localtime_r(&ts.tv_sec, &tm);
    dt[0] = (uint16_t)(tm.tm_year + 1900);
    dt[1] = (uint16_t)(tm.tm_mon + 1);
    dt[2] = (uint16_t)tm.tm_mday;
    dt[3] = (uint16_t)tm.tm_hour;
    dt[4] = (uint16_t)tm.tm_min;
    dt[5] = (uint16_t)tm.tm_sec;
    uint32_t us = (uint32_t)(ts.tv_nsec / 1000);
    memcpy(dt + 6, &us, 4);
    return 0;
}

/* ---- display ----------------------------------------------------------- */

static int hle_sceDisplayWaitVblankStart(void)
{
    /* Sleep to the next 60 Hz boundary of the monotonic clock. */
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    uint64_t now = (uint64_t)ts.tv_sec * 1000000000u + ts.tv_nsec;
    const uint64_t frame = 16666667u;
    uint64_t next = (now / frame + 1) * frame;
    ts.tv_sec = next / 1000000000u;
    ts.tv_nsec = next % 1000000000u;
    clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, NULL);
    return 0;
}

/* SceDisplayFrameBuf: size, base, pitch, pixelformat, width, height. */
static int hle_sceDisplaySetFrameBuf(const uint32_t *fb, int sync)
{
    if (fb && fb[1]) {
        const void *base = (const void *)(uintptr_t)fb[1];
        /* A surface the GXM renderer drew is shown from the GPU; anything
         * else (frames the game wrote itself) from memory. */
        if (!gxm_present_surface(base, fb[4], fb[5]))
            video_present(base, fb[2], fb[4], fb[5], fb[3]);
    }
    return 0;
}

/* ---- app manager ------------------------------------------------------- */

static int hle__sceAppMgrGetAppState(void *state, uint32_t size, uint32_t ver)
{
    memset(state, 0, size);
    return 0;
}

const HleNamed hle_misc_table[] = {
    HLE_AS("SceSysmodule", "sceSysmoduleLoadModule", hle_ok),
    HLE_AS("SceSysmodule", "sceSysmoduleUnloadModule", hle_ok),
    HLE_AS("SceSysmodule", "sceSysmoduleIsLoaded", hle_ok),
    HLE("SceCtrl", sceCtrlReadBufferPositive),
    HLE("SceCtrl", sceCtrlSetSamplingMode),
    HLE_AS("ScePower", "scePowerSetConfigurationMode", hle_ok),
    HLE("SceRtcUser", sceRtcGetCurrentTick),
    HLE("SceRtcUser", sceRtcGetCurrentClockLocalTime),
    HLE("SceDisplay", sceDisplayWaitVblankStart),
    HLE_AS("SceDisplay", "sceDisplayWaitVblankStartCB", hle_sceDisplayWaitVblankStart),
    HLE("SceDisplayUser", sceDisplaySetFrameBuf),
    HLE("SceAppMgrUser", _sceAppMgrGetAppState),
};
const unsigned hle_misc_count = sizeof(hle_misc_table) / sizeof(hle_misc_table[0]);
