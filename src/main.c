/* SPDX-License-Identifier: GPL-2.0-or-later
 * dcrt: Dragon's Crown Vita runtime, phase 1.
 *   dcrt [--run] <eboot.bin>
 * Without --run it maps the executable, binds imports and reports. With --run
 * it calls module_start; every system call the game makes is logged until
 * real implementations replace the stubs.
 */
#include <stdio.h>
#include <string.h>

#include "hle.h"
#include "loader.h"
#include "vita_elf.h"

int main(int argc, char **argv)
{
    int run = 0;
    const char *path = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--run") == 0)
            run = 1;
        else
            path = argv[i];
    }
    if (!path) {
        fprintf(stderr, "usage: %s [--run] <eboot.bin>\n", argv[0]);
        return 2;
    }
    VitaModule m;
    char err[256];
    if (vita_module_load_file(path, &m, err, sizeof(err))) {
        fprintf(stderr, "[dcrt] %s\n", err);
        return 1;
    }
    hle_register_all();
    LoadedModule lm;
    if (loader_map(&m, &lm, err, sizeof(err))) {
        fprintf(stderr, "[dcrt] %s\n", err);
        return 1;
    }
    printf("[dcrt] mapped %s at %#x (+%#x), imports bound=%u stubbed=%u\n",
           m.module_name, lm.base, lm.size, lm.bound, lm.stubbed);
    if (!run)
        return 0;
    printf("[dcrt] calling module_start at %#x\n", m.module_start);
    fflush(stdout);
    int rc = loader_call_start(&m, 0, NULL);
    printf("[dcrt] module_start returned %d\n", rc);
    return 0;
}
