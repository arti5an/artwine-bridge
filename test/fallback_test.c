/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (C) 2026 ostropunk and Artwine Bridge contributors */
/* Compare the bridge's fallbacks with libusb 1.0.30's own functions on every USB device
 * attached to this machine. Read-only: no device is opened. Needs libusb >= 1.0.30.
 *   make test-fallback */
#include "../src/unix.c"

static int fails, checks;

static void check(const char *what, long long native, long long fb, const char *ns, const char *fs)
{
    checks++;
    if (native == fb && (!ns || strcmp(ns, fs) == 0)) return;
    fails++;
    printf("  DIFF %s: libusb %lld \"%s\", fallback %lld \"%s\"\n", what, native, ns ? ns : "", fb, fs ? fs : "");
}

int main(void)
{
    static const char *const names[] = { "manufacturer", "product", "serial" };
    static const int sizes[] = { 384, 64, 8, 5, 2, 1 };
    libusb_context *ctx;
    libusb_device **list;
    ssize_t n, i;

    if (!libusb_get_device_string || !libusb_get_session_data) {
        puts("this libusb is older than 1.0.30: nothing to compare against");
        return 2;
    }
    if (libusb_init_context(&ctx, NULL, 0)) return 2;
    n = libusb_get_device_list(ctx, &list);
    for (i = 0; i < n; i++) {
        libusb_device *dev = list[i];
        struct libusb_device_descriptor d;
        char a[384], b[384], what[64];
        libusb_get_device_descriptor(dev, &d);
        a[0] = b[0] = 0;
        libusb_get_device_string(dev, LIBUSB_DEVICE_STRING_PRODUCT, a, sizeof a);
        printf("%04x:%04x bus %u addr %u  %s\n", d.idVendor, d.idProduct,
               libusb_get_bus_number(dev), libusb_get_device_address(dev), a);
        check("session_data", (long long)libusb_get_session_data(dev),
              (long long)((unsigned long)libusb_get_bus_number(dev) << 8 | libusb_get_device_address(dev)), NULL, NULL);
        for (int t = 0; t < 3; t++) {
            for (unsigned s = 0; s < sizeof sizes / sizeof *sizes; s++) {
                int rn, rf;
                memset(a, 'x', sizeof a); memset(b, 'x', sizeof b);
                rn = libusb_get_device_string(dev, t, a, sizes[s]);
                rf = fb_device_string(dev, t, b, sizes[s]);
                snprintf(what, sizeof what, "%s size %d", names[t], sizes[s]);
                check(what, rn, rf, rn >= 0 || sizes[s] > 0 ? a : NULL, b);
            }
            snprintf(what, sizeof what, "%s NULL buffer", names[t]);
            check(what, libusb_get_device_string(dev, t, NULL, 16), fb_device_string(dev, t, NULL, 16), NULL, NULL);
        }
        check("bad type", libusb_get_device_string(dev, 3, a, 8), fb_device_string(dev, 3, b, 8), NULL, NULL);
        check("zero length", libusb_get_device_string(dev, 1, a, 0), fb_device_string(dev, 1, b, 0), NULL, NULL);
    }
    libusb_free_device_list(list, 1);
    libusb_exit(ctx);
    printf("%d devices, %d checks, %d differences\n", (int)n, checks, fails);
    return fails ? 1 : 0;
}
