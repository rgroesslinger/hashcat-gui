/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Rainer Größlinger
 */

// Test helper: writes argv (minus argv[0]) as one "A <hex>" line per argument.
// Plain C on purpose: the C runtime's parser fills argv, as it does for
// hashcat. Hex framing keeps every byte visible and avoids a code-page round
// trip. Not a Qt Test binary.

#include <stdio.h>

int main(int argc, char *argv[])
{
    for (int i = 1; i < argc; ++i) {
        if (fputs("A ", stdout) == EOF) {
            return 1;
        }
        for (const unsigned char *byte = (const unsigned char *)argv[i]; *byte; ++byte) {
            if (printf("%02x", *byte) < 0) {
                return 1;
            }
        }
        if (putchar('\n') == EOF) {
            return 1;
        }
    }
    return 0;
}
