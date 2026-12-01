// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include <libusb.h>
#include <time.h>

static inline int drain_usb_endpoint(libusb_device_handle *h, unsigned char endpoint)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return LIBUSB_ERROR_IO;
    long long deadline = (long long)ts.tv_sec * 1000000000LL + ts.tv_nsec + 250000000LL;
    unsigned char buf[64];
    int total = 0;
    while (total < 32768) {
        if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return LIBUSB_ERROR_IO;
        long long remaining = deadline - ((long long)ts.tv_sec * 1000000000LL + ts.tv_nsec);
        if (remaining <= 0) break;
        unsigned timeout = (unsigned)((remaining + 999999) / 1000000);
        if (timeout > 100) timeout = 100;
        int n = 0;
        int result = libusb_bulk_transfer(h, endpoint, buf, sizeof buf, &n, timeout);
        if (result == LIBUSB_ERROR_TIMEOUT) return 0;
        if (result != 0) return result;
        if (n == 0) return 0;
        total += n;
    }
    return LIBUSB_ERROR_OVERFLOW;
}
