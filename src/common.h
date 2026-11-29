/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (C) 2026 ostropunk and Artwine Bridge contributors */
/* Shared between the PE half (libusb.dll) and the Unix half (artwine.so).
 * Both sides are x86_64 in one address space, so pointers pass through as-is. */
#ifndef BRIDGE_COMMON_H
#define BRIDGE_COMMON_H

#include <stdint.h>

struct bridge_args {
    uint64_t a[10];
    int64_t ret;
};

/* Every function the PE half can call, in id order. X(name) gives F_name and a name
 * for logs. Add new ones at the end so ids stay stable. */
#define BRIDGE_FUNCS \
    X(init_context) \
    X(exit) \
    X(set_debug) \
    X(get_device_list) \
    X(free_device_list) \
    X(ref_device) \
    X(unref_device) \
    X(get_device_descriptor) \
    X(get_active_config_descriptor) \
    X(get_config_descriptor) \
    X(free_config_descriptor) \
    X(get_bus_number) \
    X(get_device_address) \
    X(get_device_speed) \
    X(get_port_number) \
    X(get_port_numbers) \
    X(get_port_path) \
    X(get_parent) \
    X(open) \
    X(close) \
    X(get_device) \
    X(get_configuration) \
    X(set_configuration) \
    X(claim_interface) \
    X(release_interface) \
    X(set_interface_alt_setting) \
    X(clear_halt) \
    X(reset_device) \
    X(kernel_driver_active) \
    X(detach_kernel_driver) \
    X(attach_kernel_driver) \
    X(set_auto_detach_kernel_driver) \
    X(control_transfer) \
    X(bulk_transfer) \
    X(interrupt_transfer) \
    X(get_string_descriptor_ascii) \
    X(handle_events_timeout) \
    X(handle_events_timeout_completed) \
    X(hotplug_register) \
    X(hotplug_deregister) \
    X(hotplug_pop) \
    X(error_name) \
    X(strerror) \
    X(get_version) \
    X(has_capability) \
    X(open_device_with_vid_pid) \
    X(get_max_packet_size) \
    X(get_device_string) \
    X(get_session_data) \
    X(get_config_descriptor_by_value) \
    X(get_max_iso_packet_size) \
    X(get_max_alt_packet_size) \
    X(xfer_alloc) \
    X(xfer_free) \
    X(xfer_submit) \
    X(xfer_cancel) \
    X(xfer_pop) \
    X(get_next_timeout) \
    X(event_handler_active) \
    X(event_handling_ok) \
    X(try_lock_events) \
    X(lock_events) \
    X(unlock_events) \
    X(lock_event_waiters) \
    X(unlock_event_waiters) \
    X(wait_for_event) \
    X(handle_events_locked) \
    X(interrupt_event_handler) \
    X(trace)

enum bridge_func {
#define X(n) F_##n,
    BRIDGE_FUNCS
#undef X
    F_COUNT
};

#endif
