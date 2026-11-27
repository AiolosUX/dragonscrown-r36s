/* SPDX-License-Identifier: GPL-2.0-or-later
 * Common entry for unimplemented imports. Each per-import thunk loads its
 * import index into r12 and jumps here. We save r0-r3 so the dispatcher can
 * log the first four arguments, call it, and return its r0 to the game.
 */
    .syntax unified
    .arm
    .text
    .global dc_import_trampoline
    .type dc_import_trampoline, %function
dc_import_trampoline:
    push    {r0-r3}
    push    {r4, lr}
    mov     r0, r12
    add     r1, sp, #8
    bl      dc_import_dispatch
    pop     {r4, lr}
    add     sp, sp, #16
    bx      lr
    .size dc_import_trampoline, .-dc_import_trampoline
    .section .note.GNU-stack,"",%progbits
