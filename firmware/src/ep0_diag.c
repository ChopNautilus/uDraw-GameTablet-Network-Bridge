#include <stdbool.h>
#include <stdint.h>
#include "tusb.h"
#include "diag_udp.h"
#include "ep0_diag.h"

#define EP0_QUEUE_SIZE 64u

typedef struct {
    uint8_t rh;
    uint8_t bm;
    uint8_t req;
    uint16_t val;
    uint16_t idx;
    uint16_t len;
} ep0_record_t;

static volatile uint8_t wr;
static volatile uint8_t rd;
static volatile uint32_t total;
static volatile uint32_t dropped;
static ep0_record_t queue[EP0_QUEUE_SIZE];

void tud_ep0_setup_received_cb(uint8_t rh, tusb_control_request_t const *request)
{
    uint8_t next = (uint8_t)((wr + 1u) % EP0_QUEUE_SIZE);
    total++;
    if (next == rd) {
        dropped++;
        return;
    }
    queue[wr] = (ep0_record_t){
        rh, request->bmRequestType, request->bRequest,
        request->wValue, request->wIndex, request->wLength
    };
    wr = next;
}

void ep0_diag_periodic(void)
{
    static bool have_last;
    static ep0_record_t last;
    static uint32_t repeated;
    static uint32_t last_summary_total;

    if (rd != wr) {
        ep0_record_t current = queue[rd];
        rd = (uint8_t)((rd + 1u) % EP0_QUEUE_SIZE);

        bool same = have_last &&
            current.rh == last.rh && current.bm == last.bm &&
            current.req == last.req && current.val == last.val &&
            current.idx == last.idx && current.len == last.len;

        if (same) {
            repeated++;
        } else {
            if (repeated != 0u) {
                diag_log("EP0 REPEAT previous=%lu", (unsigned long)repeated);
                repeated = 0;
            }
            last = current;
            have_last = true;
            diag_log("EP0 SETUP rh=%u bm=%02X req=%02X value=%04X index=%04X len=%u",
                     current.rh, current.bm, current.req,
                     current.val, current.idx, current.len);
        }
    }

    if (total - last_summary_total >= 256u) {
        last_summary_total = total;
        diag_log("EP0 SUMMARY total=%lu dropped=%lu repeated_current=%lu",
                 (unsigned long)total, (unsigned long)dropped,
                 (unsigned long)repeated);
    }
}
