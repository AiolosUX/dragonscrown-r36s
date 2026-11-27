/* SPDX-License-Identifier: GPL-2.0-or-later
 * Registry of native implementations. Each module (kernel, gxm, ngs...) adds
 * a table here as it is written. Phase 1 has none, so every import is logged.
 */
#ifndef DC_HLE_H
#define DC_HLE_H

void hle_register_all(void);

#endif
