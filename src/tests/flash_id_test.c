/* SPDX-License-Identifier: MPL-2.0 */
#include <stdio.h>
#include "../device/flash_id.h"

int main(void)
{
    unsigned accepted = 0;
    for (uint32_t id = 0; id <= 0xFFFFFFu; ++id)
        accepted += fm1_flash_supported(id) != 0;
    if (accepted != 2 || !fm1_flash_supported(0x856014u) ||
        !fm1_flash_supported(0xB36014u) || fm1_flash_supported(0xFFB36014u)) {
        fputs("Unexpected FM-1 flash ID allowlist\n", stderr);
        return 1;
    }
    puts("PASS: only 856014 and B36014 accepted across all 24-bit JEDEC IDs");
    return 0;
}
