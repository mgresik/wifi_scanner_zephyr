#include "wifi_scanner.h"

LOG_MODULE_REGISTER(wifi_scanner, LOG_LEVEL_INF);

K_SEM_DEFINE(scan_done, 0, 1);
K_THREAD_STACK_DEFINE(wifi_stack, WIFI_STACK_SIZE);

WifiScanner::WifiScanner()
        : network_count(0)
{
    k_mutex_init(&count_mutex);
}

void WifiScanner::wifi_event_handler(struct net_mgmt_event_callback *cb, uint64_t mgmt_event, struct net_if *iface)
{
    ARG_UNUSED(iface);

    auto *scanner = CONTAINER_OF(cb, WifiScanner, wifi_cb);

    switch (mgmt_event)
    {
    case NET_EVENT_WIFI_SCAN_RESULT:
    {
        const auto *result = static_cast<const wifi_scan_result *>(cb->info);
        if (result == nullptr)
        {
            break;
        }

        k_mutex_lock(&scanner->count_mutex, K_FOREVER);
        scanner->network_count++;
        k_mutex_unlock(&scanner->count_mutex);

        LOG_INF("SSID: %.*s | RSSI: %d dBm | Channel: %u | Security: %d", result->ssid_length, reinterpret_cast<const char *>(result->ssid),
               result->rssi, result->channel, static_cast<int>(result->security));

        break;
    }

    case NET_EVENT_WIFI_SCAN_DONE:
        LOG_INF("Wi-Fi scan completed");
        k_sem_give(&scan_done);
        break;

    default:
        break;
    }
}

int WifiScanner::start()
{
    struct net_if *iface = net_if_get_default();

    if (iface == nullptr)
    {
        LOG_ERR("ERROR: No network interface found");
        return -ENODEV;
    }

    net_mgmt_init_event_callback(&wifi_cb, wifi_event_handler, 
                                NET_EVENT_WIFI_SCAN_RESULT | NET_EVENT_WIFI_SCAN_DONE);
    net_mgmt_add_event_callback(&wifi_cb);

    int ret = net_if_up(iface);
    if (ret != 0 && ret != -EALREADY)
    {
        LOG_ERR("ERROR: net_if_up failed: %d", ret);
        return ret;
    }

    LOG_INF("ESP32-S3 Wi-Fi scanner started");

    while (true)
    {
        k_mutex_lock(&count_mutex, K_FOREVER);
        network_count = 0;
        k_mutex_unlock(&count_mutex);
        LOG_INF("Scanning Wi-Fi networks...");

        ret = net_mgmt(NET_REQUEST_WIFI_SCAN, iface, nullptr, 0);
        if (ret != 0)
        {
            LOG_ERR("ERROR: Wi-Fi scan request failed: %d", ret);
        }
        else
        {
            ret = k_sem_take(&scan_done, K_SECONDS(30));

            if (ret != 0)
            {
                LOG_INF("WARNING: Wi-Fi scan timed out");
            }
            else
            {
                LOG_INF("Found %d networks", getNetworkCount());
            }
        }

        k_sleep(K_SECONDS(10));
    }

    return 0;
}

int WifiScanner::getNetworkCount()
{
    k_mutex_lock(&count_mutex, K_FOREVER);
    int count = network_count;
    k_mutex_unlock(&count_mutex);

    return count;
}

void WifiScanner::wifi_thread_entry(void)
{
    LOG_INF("Wi-Fi thread started");

    k_thread_create( &wifi_thread_data, wifi_stack, K_THREAD_STACK_SIZEOF(wifi_stack), 
                    [](void* handle, void*, void*) { static_cast<WifiScanner*>(handle)->start(); }, 
                    this, nullptr, nullptr, WIFI_PRIORITY, 0, K_NO_WAIT);

    LOG_INF("Wi-Fi scanner stopped");
}