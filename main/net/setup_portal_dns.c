/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
#include "net/setup_portal_dns.h"

#include "esp_netif_net_stack.h"
#include "lwip/netif.h"
#include "lwip/udp.h"
#include "net/setup_portal_protocol.h"

#define DNS_PORT 53

/* The PCB and all packet processing belong to the lwIP thread. */
static struct udp_pcb *s_dns;

static void receive_query(void *arg, struct udp_pcb *pcb, struct pbuf *query, const ip_addr_t *client, u16_t port)
{
    struct netif *ap = ip_current_input_netif();
    if (ap == NULL || ap != esp_netif_get_netif_impl(arg)) {
        pbuf_free(query);
        return;
    }

    uint8_t packet[SETUP_PORTAL_DNS_PACKET_SIZE];
    u16_t copied = pbuf_copy_partial(query, packet, sizeof(packet), 0);
    uint32_t ipv4_be = ip4_addr_get_u32(netif_ip4_addr(ap));
    size_t len = ipv4_be != 0 ? setup_portal_dns_reply(packet, copied, sizeof(packet), ipv4_be) : 0;
    if (len != 0) {
        struct pbuf *reply = pbuf_alloc(PBUF_TRANSPORT, len, PBUF_RAM);
        if (reply != NULL) {
            if (pbuf_take(reply, packet, len) == ERR_OK) {
                (void)udp_sendto_if(pcb, reply, client, port, ap);
            }
            pbuf_free(reply);
        }
    }
    pbuf_free(query);
}

static esp_err_t start_dns(void *arg)
{
    if (s_dns != NULL) {
        return ESP_OK;
    }
    esp_netif_ip_info_t info;
    if (esp_netif_get_ip_info(arg, &info) != ESP_OK || info.ip.addr == 0) {
        return ESP_ERR_INVALID_STATE;
    }
    struct udp_pcb *pcb = udp_new_ip_type(IPADDR_TYPE_V4);
    if (pcb == NULL) {
        return ESP_ERR_NO_MEM;
    }
    /* DHCP offers this address as DNS. The AP's lwIP interface may only be added
     * when the AP_START event runs, so check the incoming interface per packet. */
    ip_addr_t address;
    ip_addr_set_ip4_u32_val(address, info.ip.addr);
    if (udp_bind(pcb, &address, DNS_PORT) != ERR_OK) {
        udp_remove(pcb);
        return ESP_FAIL;
    }
    udp_recv(pcb, receive_query, arg);
    s_dns = pcb;
    return ESP_OK;
}

static esp_err_t stop_dns(void *arg)
{
    (void)arg;
    if (s_dns != NULL) {
        udp_remove(s_dns);
        s_dns = NULL;
    }
    return ESP_OK;
}

esp_err_t setup_portal_dns_start(esp_netif_t *ap)
{
    return esp_netif_tcpip_exec(start_dns, ap);
}

esp_err_t setup_portal_dns_stop(void)
{
    return esp_netif_tcpip_exec(stop_dns, NULL);
}
