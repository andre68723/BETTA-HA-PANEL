/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
#include "net/setup_portal_protocol.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static const uint8_t query[] = {
    0xBE, 0x77, 1, 0, 0, 1, 0, 0, 0, 0, 0, 1,
    7, 'c', 'a', 'p', 't', 'i', 'v', 'e', 5, 'a', 'p', 'p', 'l', 'e', 3, 'c', 'o', 'm', 0,
    0, 1, 0, 1,
    0, 0, 41, 4, 208, 0, 0, 0, 0, 0, 0, /* EDNS record */
};

int main(void)
{
    uint8_t packet[SETUP_PORTAL_DNS_PACKET_SIZE];
    const uint8_t ip[] = {192, 168, 4, 1};
    uint32_t ipv4_be;
    memcpy(&ipv4_be, ip, sizeof(ip));
    const size_t question_end = sizeof(query) - 11;

    for (size_t len = 0; len < question_end; ++len) {
        memcpy(packet, query, sizeof(query));
        assert(setup_portal_dns_reply(packet, len, sizeof(packet), ipv4_be) == 0);
    }
    memcpy(packet, query, sizeof(query));
    assert(setup_portal_dns_reply(packet, sizeof(query), sizeof(packet), ipv4_be) == question_end + 16);
    const uint8_t header[] = {0xBE, 0x77, 0x85, 0, 0, 1, 0, 1, 0, 0, 0, 0};
    const uint8_t answer[] = {0xC0, 0x0C, 0, 1, 0, 1, 0, 0, 0, 0, 0, 4, 192, 168, 4, 1};
    assert(memcmp(packet, header, sizeof(header)) == 0);
    assert(memcmp(packet + sizeof(header), query + sizeof(header), question_end - sizeof(header)) == 0);
    assert(memcmp(packet + question_end, answer, sizeof(answer)) == 0);

    memcpy(packet, query, sizeof(query));
    packet[question_end - 3] = 28; /* AAAA produces a successful response with no answers. */
    assert(setup_portal_dns_reply(packet, sizeof(query), sizeof(packet), ipv4_be) == question_end);
    assert(packet[7] == 0 && packet[11] == 0);

    memcpy(packet, query, sizeof(query));
    assert(setup_portal_dns_reply(packet, sizeof(query), sizeof(query), ipv4_be) == 0);
    packet[12] = 0xC0;
    assert(setup_portal_dns_reply(packet, sizeof(query), sizeof(packet), ipv4_be) == 0);
    memcpy(packet, query, sizeof(query));
    packet[5] = 2;
    assert(setup_portal_dns_reply(packet, sizeof(query), sizeof(packet), ipv4_be) == 0);
    memcpy(packet, query, sizeof(query));
    packet[2] |= 0x80;
    assert(setup_portal_dns_reply(packet, sizeof(query), sizeof(packet), ipv4_be) == 0);

    assert(setup_portal_is_probe("/hotspot-detect.html"));
    assert(setup_portal_is_probe("/library/test/success.html"));
    assert(setup_portal_is_probe("/generate_204?probe=1"));
    assert(setup_portal_is_probe("/gen_204"));
    assert(setup_portal_is_probe("/connecttest.txt"));
    assert(setup_portal_is_probe("/ncsi.txt"));
    assert(setup_portal_is_probe("/captiveportal/generate_204"));
    assert(setup_portal_is_probe("/canonical.html"));
    assert(!setup_portal_is_probe("/"));
    assert(!setup_portal_is_probe("/api/settings"));
    assert(!setup_portal_is_probe("/generate_204.txt"));
    assert(!setup_portal_is_probe("/api/wifi/scan?next=/hotspot-detect.html"));
    puts("setup portal protocol tests passed");
}
