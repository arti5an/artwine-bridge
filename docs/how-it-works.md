# How Artwine Bridge works

Back to the [README](../README.md).

## The two halves

`libusb.dll` is a small Windows DLL built with MinGW. On first use it loads `artwine.so` from its own
folder through Wine's unix-library interface (`__wine_load_unix_lib`), then forwards each call as a
single argument block. Both halves run in the same 64-bit process, so device handles and descriptor
pointers pass through unchanged; only Windows' 32-bit `timeval` and `long` are converted.

```
MiniFreak V.exe ──► libusb.dll (Artwine, Windows side)
                        │  Wine unix call
                        ▼
                    artwine.so (Linux side) ──► libusb-1.0 ──► USB ──► MiniFreak
```

## Hotplug events

Hotplug callbacks are queued on the Linux side. They run on the app's own thread the next time it
handles libusb events or finishes a synchronous transfer (libusb handles events during those too,
and MiniFreak V does most of its work with them). Like libusb, the bridge passes the callback the
device's real context, even when the app registered with the default (`NULL`) context; otherwise
MiniFreak V ignores the events.

## Safety

- The bridge never detaches the kernel's audio or MIDI driver, so the device's normal MIDI port
  keeps working while the app uses its own interface.
- It skips re-selecting a USB configuration that's already active, because on Linux that would fail
  or reset the device.

## Older libusb

MiniFreak V uses two functions that are new in libusb 1.0.30: `libusb_get_device_string` and
`libusb_get_session_data`. `artwine.so` links to them weakly. With libusb 1.0.27 to 1.0.29 they're
missing, so the bridge does what libusb 1.0.30 does on Linux: it reads the device's `manufacturer`,
`product` or `serial` file in `/sys/bus/usb/devices/`, and builds the session value from the bus
number and device address.

How well this is tested:

- It gave the same results as libusb 1.0.30 on every device tested, including a MiniFreak.
- With the fallback forced, MiniFreak V 5.1.1 linked to a MiniFreak, and presets and knobs followed
  in both directions.
- It hasn't been tried with a synth on a system that actually has an older libusb.
- Firmware updates haven't been tried with the fallback at all.

For testing, `ARTWINE_FALLBACK=1` forces the fallback with any libusb, and `make test-fallback`
compares both methods on every attached USB device (read-only; nothing is opened).
