#include "strict_mode.h"
#include "diag_udp.h"
#include <string.h>

static bool first_output_received;
static uint8_t output_report[8];
static uint8_t feature_report[8];
static uint32_t output_count;

void strict_mode_init(void)
{
    first_output_received = false;
    output_count = 0;
    memset(output_report, 0, sizeof(output_report));
    memset(feature_report, 0, sizeof(feature_report));
    diag_log("V13.1 STRICT init wait_first_output=0 interval_us=6000 input=27 output=8 feature=8");
}

void strict_mode_on_set_report(uint8_t report_id, uint8_t report_type,
                               const uint8_t *data, uint16_t length)
{
    (void)report_id;
    output_count++;
    if (report_type == 2 && length == 8) {
        memcpy(output_report, data, 8);
        if (!first_output_received) {
            first_output_received = true;
            diag_log("V13 HOST READY first_output count=%lu data=%02X %02X %02X %02X %02X %02X %02X %02X",
                     (unsigned long)output_count,
                     data[0], data[1], data[2], data[3],
                     data[4], data[5], data[6], data[7]);
        }
    } else if (report_type == 3 && length == 8) {
        memcpy(feature_report, data, 8);
        diag_log("V13 FEATURE SET len=8");
    }
}

bool strict_mode_host_ready(void)
{
    return first_output_received;
}

void strict_mode_build_report(uint8_t r[27])
{
    static const uint8_t rpc3_neutral[27] = {
        0x00,0x00,0x0F,0x80,0x80,0x80,0x80,
        0x00,0x00,0x00,0x00,0x00,0x00,0x72,0x00,
        0x0F,0x0F,0xFF,0xFF,
        0x00,0x02,0x00,0x02,0x00,0x02,0x00,0x02
    };
    memcpy(r, rpc3_neutral, sizeof(rpc3_neutral));
}

uint16_t strict_mode_get_report(uint8_t report_id, uint8_t report_type,
                                uint8_t *buffer, uint16_t requested_length)
{
    (void)report_id;
    const uint8_t *source = 0;
    uint16_t length = 0;
    if (report_type == 2) {
        source = output_report;
        length = 8;
    } else if (report_type == 3) {
        source = feature_report;
        length = 8;
    }
    if (!source) return 0;
    if (length > requested_length) length = requested_length;
    memcpy(buffer, source, length);
    return length;
}
