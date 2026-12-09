/*
 * OpleLabs SDK example: one report with two measuring points, sealed and printed.
 * MIT No Attribution - copy freely. Replace udp_send / udp_receive with your stack.
 */
#include <stdio.h>
#include <stdint.h>
#include "oplelabs.h"

#define DID     "ext_0123456789"                                                    /* from the portal */
#define KEY_HEX "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f"   /* from the portal */

/* Your platform provides these. */
static uint32_t unix_time(void) { return 1796000000u; }
static uint32_t random32(void)  { return 0x12345678u; }

int main(void)
{
    ol_device_t dev;
    uint8_t key[OL_KEY_LEN], dgram[OL_MAX_DATAGRAM];
    char json[400];
    ol_report_t r;
    uint32_t ts = unix_time();
    int jlen, n, i;

    if (ol_key_from_hex(KEY_HEX, key) || ol_device_init(&dev, DID, key)) return 1;

    ol_report_begin(&r, json, sizeof json, &dev, ts, 1, 0, 900, 0, 1);
    ol_report_str(&r, "fwVer", "1.0.0");
    ol_report_int(&r, "wakeSec", 900);
    ol_report_node_begin(&r, DID);                 /* the device's own sensors */
    ol_report_sample_begin(&r);
    ol_report_value(&r, "t", 21.54, 2);
    ol_report_value(&r, "b", 3.71, 2);
    ol_report_sample_end(&r);
    ol_report_node_end(&r);
    ol_report_node_begin(&r, "soil1");             /* a second measuring point */
    ol_report_sample_begin(&r);
    ol_report_value(&r, "sm", 23.5, 1);            /* key defined in your profile */
    ol_report_sample_end(&r);
    ol_report_node_end(&r);
    jlen = ol_report_end(&r);
    if (jlen < 0) { printf("report error %d\n", jlen); return 1; }
    printf("report: %s\n", json);

    n = ol_seal(&dev, json, (size_t)jlen, ts, random32(), dgram, sizeof dgram);
    if (n < 0) { printf("seal error %d\n", n); return 1; }
    printf("datagram (%d B): ", n);
    for (i = 0; i < n; i++) printf("%02x", dgram[i]);
    printf("\n");
    /* udp_send(OL_INGEST_HOST, OL_INGEST_PORT, dgram, n);
       len = udp_receive(reply, sizeof reply, 3000);
       if (ol_open_reply(&dev, reply, len, ts, plain, sizeof plain) > 0 && ol_reply_ack(plain) > 0) -> stored */
    return 0;
}
