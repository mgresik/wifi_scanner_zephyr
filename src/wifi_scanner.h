#pragma once

#include "libs_app.h"
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_mgmt.h>
#include <zephyr/net/wifi_mgmt.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/util.h>

#include <errno.h>

#define WIFI_PRIORITY 5
#define WIFI_STACK_SIZE 4096

class WifiScanner
{
public:
    WifiScanner();

    int start();
    int getNetworkCount();
    void wifi_thread_entry(void);

private:
    static void wifi_event_handler(struct net_mgmt_event_callback *cb, uint64_t mgmt_event, struct net_if *iface);

    int network_count;
    struct k_thread wifi_thread_data;
    struct k_mutex count_mutex;
    struct net_mgmt_event_callback wifi_cb;
};
