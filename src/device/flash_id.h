/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include <stdint.h>

/* FM-1 production parts with the same 1 MiB layout, 4 KiB sectors,
 * 256-byte pages and 16-byte UID. Capacity alone does not qualify a part. */
static inline int fm1_flash_supported(uint32_t jedec)
{
    return jedec == 0x856014u ||  /* Puya P25Q80H */
           jedec == 0xB36014u;    /* UCUN UC25HQ80 */
}
