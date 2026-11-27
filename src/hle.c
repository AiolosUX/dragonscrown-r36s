/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "hle.h"

#include <stdlib.h>
#include <string.h>

#include "loader.h"

/* Test hook used by tests/run_synthetic.sh: SceDcTest::triple returns r0*3,
 * proving that a bound native function receives arguments and returns. */
static int dc_test_triple(int x) { return x * 3; }

void hle_register_all(void)
{
    const char *t = getenv("DCRT_SELFTEST");
    if (t && strcmp(t, "1") == 0) {
        static const HleBinding test[] = {
            {"SceDcTest", 0x11111111u, (HleFunc)dc_test_triple},
        };
        hle_register(test, 1);
    }
}
