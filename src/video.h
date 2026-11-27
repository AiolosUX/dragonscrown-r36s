/* SPDX-License-Identifier: GPL-2.0-or-later
 * Window, presentation and controller input through SDL2 and OpenGL ES 2.
 * SDL2 and the GL library are loaded at run time with dlopen, so the
 * runtime starts (headless) on systems without them, such as the test
 * runner. DCRT_HEADLESS=1 forces headless mode.
 */
#ifndef DC_VIDEO_H
#define DC_VIDEO_H

#include <stdint.h>

/* Opens the window on first use. Returns 0 when video is available. */
int video_init(void);
int video_active(void);

/* Shows a Vita framebuffer: base points at width x height pixels with
 * pitch pixels per row. Only A8B8G8R8 (format 0) is handled. */
void video_present(const void *base, uint32_t pitch, uint32_t width,
                   uint32_t height, uint32_t format);

/* Vita controller state: SCE_CTRL_* button bits and sticks (0..255,
 * 128 centred). Pumps window events when video is active. */
typedef struct {
    uint32_t buttons;
    uint8_t lx, ly, rx, ry;
} VideoPad;
void video_read_pad(VideoPad *pad);

#endif
