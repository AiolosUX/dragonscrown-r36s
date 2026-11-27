/* SPDX-License-Identifier: GPL-2.0-or-later
 * dcrt: Dragon's Crown Vita runtime, phase 1.
 *   dcrt [--run] <eboot.bin>
 * Without --run it maps the executable, binds imports and reports. With --run
 * it calls module_start; every system call the game makes is logged until
 * real implementations replace the stubs.
 */
#define _GNU_SOURCE
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <ucontext.h>
#include <unistd.h>

#include "hle.h"
#include "loader.h"
#include "vita_elf.h"

/* Prints where the game faulted, so a crash on the device can be traced
 * back to an address in eboot.bin. */
static void on_fault(int sig, siginfo_t *si, void *ctx)
{
    const ucontext_t *uc = ctx;
    const mcontext_t *mc = &uc->uc_mcontext;
    int thumb = (mc->arm_cpsr >> 5) & 1;
    char buf[320];
    int n = snprintf(buf, sizeof(buf),
                     "[dcrt] signal %d (%s) pc=%#lx mode=%s lr=%#lx sp=%#lx "
                     "fault_addr=%#lx r0=%#lx r1=%#lx r2=%#lx r3=%#lx r12=%#lx\n",
                     sig, strsignal(sig), mc->arm_pc, thumb ? "thumb" : "arm",
                     mc->arm_lr, mc->arm_sp, (unsigned long)si->si_addr,
                     mc->arm_r0, mc->arm_r1, mc->arm_r2, mc->arm_r3, mc->arm_ip);
    if (n > 0)
        (void)!write(2, buf, (size_t)n);
    if (mc->arm_pc >= 0x81000000ul && mc->arm_pc < 0x82000000ul) {
        const unsigned char *p = (const unsigned char *)(mc->arm_pc & ~1ul);
        n = snprintf(buf, sizeof(buf),
                     "[dcrt] code at pc: %02x%02x %02x%02x %02x%02x %02x%02x "
                     "(eboot offset %#lx)\n",
                     p[1], p[0], p[3], p[2], p[5], p[4], p[7], p[6],
                     (mc->arm_pc & ~1ul) - 0x81000000ul);
        if (n > 0)
            (void)!write(2, buf, (size_t)n);
    }
    _exit(128 + sig);
}

static void install_fault_handlers(void)
{
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = on_fault;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGILL, &sa, NULL);
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGBUS, &sa, NULL);
    sigaction(SIGTRAP, &sa, NULL);
}

int main(int argc, char **argv)
{
    install_fault_handlers();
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
