# Vita3K subset

Files copied from the Vita3K emulator (https://github.com/Vita3K/Vita3K),
GPL-2.0-or-later, at commit 6f8e4e23799bd6200b4ffe9076e8db92862f14b3
(2026-11-27). Copyright the Vita3K team; see `licenses/Vita3K-GPL-2.txt`.

Included: `vita3k/shader` (GXP/USSE to SPIR-V/GLSL recompiler),
`vita3k/gxm` (types, functions, gxp.cpp, color.cpp, textures.cpp,
attributes.cpp), `vita3k/features/include/features/state.h`, a few headers
from `vita3k/util/include/util`, and
`vita3k/renderer/src/texture/astc_formats.inc`.

## Changes made for dcrt

- `shader/src/spirv_recompiler.cpp`: the `#ifdef __ANDROID__` blocks also
  apply when `DCRT_GLES` is defined, so shaders are generated for OpenGL ES;
  the GLSL ES version comes from `DCRT_GLSL_ES_VERSION` (default 310)
  instead of a fixed 320.
- Vita3K's `util/log.h` and `util/fs.h` are replaced by small stand-ins in
  `src/vita3k_shim/` (fmt only, no spdlog or boost).

Nothing else is modified.
