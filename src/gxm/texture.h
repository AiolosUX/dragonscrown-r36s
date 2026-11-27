// SPDX-License-Identifier: GPL-2.0-or-later
// Turning SceGxmTexture memory into OpenGL ES textures.
#pragma once

#include <cstdint>

#include <gxm/types.h>

#include "gl.h"

namespace dcgxm {

// GL texture target for a GXM texture (2D or cube map).
GLenum texture_target(const SceGxmTexture &texture);

// Bytes of guest memory read when uploading every mip of every face.
uint32_t texture_source_size(const SceGxmTexture &texture);

// Decodes the texture from guest memory and uploads all of its levels to
// the texture object bound to texture_target(). Returns false when the
// format cannot be shown (the texture is then left as is).
bool upload_texture(const SceGxmTexture &texture);

// Sampler state and component swizzle of the bound texture object.
void apply_sampler_state(const SceGxmTexture &texture, GLenum target);
void apply_swizzle(SceGxmTextureFormat format, GLenum target);

} // namespace dcgxm
