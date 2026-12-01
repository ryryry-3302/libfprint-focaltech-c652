// SPDX-License-Identifier: LGPL-2.1-or-later
#include <assert.h>
#include <libusb.h>
#include <stdio.h>
#include <time.h>
static int mode, packets;
static long nanoseconds;
static int fake_clock(clockid_t clock, struct timespec *t) {
    (void)clock; t->tv_sec = 0; t->tv_nsec = nanoseconds; return 0;
}
static int fake_bulk(libusb_device_handle *h, unsigned char ep, unsigned char *data,
                     int size, int *n, unsigned timeout) {
    (void)h; (void)ep; (void)data; assert(timeout > 0 && timeout <= 100);
    packets++; *n = size;
    if (mode == 1 || (mode == 2 && packets > 2)) return LIBUSB_ERROR_TIMEOUT;
    if (mode == 3) return LIBUSB_ERROR_NO_DEVICE;
    if (mode == 4) nanoseconds += 100000000;
    return 0;
}
#define libusb_bulk_transfer fake_bulk
#define clock_gettime fake_clock
#include "usb_drain.h"
int main(void) {
    mode = 0; packets = 0; nanoseconds = 0;
    assert(drain_usb_endpoint(NULL, 0x81) == LIBUSB_ERROR_OVERFLOW);
    assert(packets == 512);
    for (mode = 1; mode <= 2; mode++) {
        packets = 0; nanoseconds = 0;
        assert(drain_usb_endpoint(NULL, 0x81) == 0); assert(packets <= 3);
    }
    mode = 3; packets = 0; nanoseconds = 0;
    assert(drain_usb_endpoint(NULL, 0x81) == LIBUSB_ERROR_NO_DEVICE);
    mode = 4; packets = 0; nanoseconds = 0;
    assert(drain_usb_endpoint(NULL, 0x81) == LIBUSB_ERROR_OVERFLOW); assert(packets == 3);
    puts("diagnostic USB drain: byte limit, deadline, quiet endpoint and unplug passed");
}
