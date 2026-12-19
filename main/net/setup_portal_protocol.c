/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
#include "net/setup_portal_protocol.h"

#include <string.h>

size_t setup_portal_dns_reply(uint8_t *packet, size_t query_len, size_t capacity, uint32_t ipv4_be)
{
    const size_t header_len = 12;
    if (query_len < header_len || query_len > capacity ||
        (packet[2] & 0xFE) != 0 || packet[4] != 0 || packet[5] != 1 ||
        packet[6] != 0 || packet[7] != 0 || packet[8] != 0 || packet[9] != 0) {
        return 0;
    }

    /* The only question is the first name in the message, so it has no earlier name to point to. */
    size_t cursor = header_len;
    size_t name_end = header_len + 255;
    for (;;) {
        if (cursor >= query_len || cursor >= name_end) {
            return 0;
        }
        uint8_t label_len = packet[cursor++];
        if (label_len == 0) {
            break;
        }
        if (label_len > 63 || label_len > query_len - cursor) {
            return 0;
        }
        cursor += label_len;
    }
    if (query_len - cursor < 4) {
        return 0;
    }

    bool answer_a = packet[cursor] == 0 && packet[cursor + 1] == 1 &&
                    packet[cursor + 2] == 0 && packet[cursor + 3] == 1;
    cursor += 4;
    const uint8_t answer[] = {
        0xC0, 0x0C,             /* Name pointer to the question. */
        0, 1, 0, 1,             /* A, IN. */
        0, 0, 0, 0,             /* TTL 0: do not cache beyond the setup network. */
        0, 4,                   /* IPv4 address length. */
    };
    if (answer_a && capacity - cursor < sizeof(answer) + sizeof(ipv4_be)) {
        return 0;
    }

    packet[2] |= 0x84;          /* Response, authoritative, preserve recursion-desired. */
    packet[3] = 0;
    packet[7] = answer_a ? 1 : 0;
    packet[10] = packet[11] = 0; /* Omit additional records such as EDNS. */
    if (answer_a) {
        memcpy(packet + cursor, answer, sizeof(answer));
        cursor += sizeof(answer);
        memcpy(packet + cursor, &ipv4_be, sizeof(ipv4_be));
        cursor += sizeof(ipv4_be);
    }
    return cursor;
}

bool setup_portal_is_probe(const char *uri)
{
    static const char *const paths[] = {
        "/hotspot-detect.html",
        "/library/test/success.html",
        "/generate_204",
        "/gen_204",
        "/connecttest.txt",
        "/ncsi.txt",
        "/redirect",
        "/captiveportal/generate_204",
        "/canonical.html",
    };
    size_t path_len = strcspn(uri, "?");
    for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); ++i) {
        if (path_len == strlen(paths[i]) && memcmp(uri, paths[i], path_len) == 0) {
            return true;
        }
    }
    return false;
}
