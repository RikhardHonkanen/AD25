/**
 * @file main.c
 * @author Faroch Mehri (faroch.mehri@ya.se)
 * @brief Provisioning using SmartConfig and EspTouch V1.
 *        SmartConfig is a provisioning technique which uses broadcast UDP packets to transfer the SSID and password to connect
 *        the WiFi module to the Internet. To use this provisioning method on ESP32 you need to install Espressif EspTouch
 *        on your phone in order to transfer the SSID and password of the network your phone is connected to, to ESP32.
 *        Look at https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/network/esp_smartconfig.html
 *
 * @version 0.1
 * @date 2025-08-24
 *
 * @copyright Copyright (c) 2025
 *
 */

#include <time.h>
#include <string.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_wifi.h"
#include "esp_eap_client.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_smartconfig.h"
#include "esp_sntp.h"
#include "driver/gpio.h"

#define NAMESPACE "wifi"
#define SSID_KEY "ssid"
#define PASS_KEY "pass"

#define TAG "Exercise"

static TaskHandle_t reset_handle;
static volatile bool provisioning;

// Define the GPIO interrupt handler
static void button_isr(void *)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    vTaskNotifyGiveFromISR(reset_handle, &xHigherPriorityTaskWoken);

    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

static void reset_task(void *)
{
    ESP_ERROR_CHECK(gpio_reset_pin(GPIO_NUM_4));
    ESP_ERROR_CHECK(gpio_set_direction(GPIO_NUM_4, GPIO_MODE_INPUT));
    ESP_ERROR_CHECK(gpio_set_pull_mode(GPIO_NUM_4, GPIO_PULLUP_ONLY));
    ESP_ERROR_CHECK(gpio_set_intr_type(GPIO_NUM_4, GPIO_INTR_NEGEDGE));
    ESP_ERROR_CHECK(gpio_install_isr_service(0));                        // Install the GPIO ISR handler service
    ESP_ERROR_CHECK(gpio_isr_handler_add(GPIO_NUM_4, button_isr, NULL)); // Add the ISR handler

    while (1)
    {
        if (0 < ulTaskNotifyTake(pdTRUE, portMAX_DELAY))
        {
            nvs_handle_t handle = 0;
            if (ESP_OK == nvs_open(NAMESPACE, NVS_READWRITE, &handle))
            {
                (void)nvs_erase_all(handle);
                (void)nvs_commit(handle);
                nvs_close(handle);

                esp_restart();
            }
            else
            {
                ESP_LOGE(TAG, "Failed to reset the WiFi credentials!");
            }
        }
    }
}

static void time_sync_notification(struct timeval *tv)
{
    struct tm tminfo = {0};
    (void)localtime_r(&tv->tv_sec, &tminfo);
    ESP_LOGI(TAG, "Time is set: %s", asctime(&tminfo));
}

static bool nvs_get_credentials(char *ssid, char *pass)
{
    size_t len;
    bool status = false;
    nvs_handle_t handle = 0;

    if (ESP_OK != nvs_open(NAMESPACE, NVS_READONLY, &handle))
    {
        ESP_ERROR_CHECK(nvs_open(NAMESPACE, NVS_READWRITE, &handle));
        nvs_close(handle);
        ESP_ERROR_CHECK(nvs_open(NAMESPACE, NVS_READONLY, &handle));
    }

    if (ESP_OK == nvs_get_str(handle, SSID_KEY, NULL, &len)) // To get the string length
    {
        if (len <= sizeof(((wifi_config_t *)NULL)->sta.ssid))
        {
            if (ESP_OK == nvs_get_str(handle, SSID_KEY, ssid, &len))
            {
                if (ESP_OK == nvs_get_str(handle, PASS_KEY, NULL, &len)) // To get the string length
                {
                    if (len <= sizeof(((wifi_config_t *)NULL)->sta.password))
                    {
                        if (ESP_OK == nvs_get_str(handle, PASS_KEY, pass, &len))
                        {
                            status = true;
                        }
                    }
                }
            }
        }
    }
    nvs_close(handle);

    return status;
}

static bool nvs_set_credentials(const char *ssid, const char *pass)
{
    bool status = false;
    nvs_handle_t handle = 0;

    if (ESP_OK == nvs_open(NAMESPACE, NVS_READWRITE, &handle))
    {
        if ((ESP_OK == nvs_set_str(handle, SSID_KEY, ssid)) && (ESP_OK == nvs_set_str(handle, PASS_KEY, pass)))
        {
            if (ESP_OK == nvs_commit(handle))
            {
                status = true;
            }
        }

        nvs_close(handle);
    }

    return status;
}

static void event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
    {
        assert(pdTRUE == xTaskCreate(reset_task, "Reset Task", 2048, NULL, 3, &reset_handle));

        if (provisioning)
        {
            ESP_LOGI(TAG, "Start Provisioning ...");
            ESP_ERROR_CHECK(esp_smartconfig_set_type(SC_TYPE_ESPTOUCH));
            smartconfig_start_config_t cfg = SMARTCONFIG_START_CONFIG_DEFAULT();
            ESP_ERROR_CHECK(esp_smartconfig_start(&cfg));
        }
        else
        {
            esp_wifi_connect();
        }
    }
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
    {
        esp_wifi_connect();
        ESP_LOGI(TAG, "Retrying to connect to the AP");
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
    {
        ESP_LOGI(TAG, "WiFi Connected to AP");

        esp_sntp_setoperatingmode(SNTP_OPMODE_POLL);
        esp_sntp_setservername(0, "pool.ntp.org");
        esp_sntp_set_time_sync_notification_cb(time_sync_notification);
        esp_sntp_init();
        setenv("TZ", "CET-1CEST,M3.5.0/02:00:00,M10.5.0/03:00:00", 1);
        tzset();
    }
    else if (event_base == SC_EVENT && event_id == SC_EVENT_GOT_SSID_PSWD)
    {
        ESP_LOGI(TAG, "Got SSID and Password");

        smartconfig_event_got_ssid_pswd_t *evt = (smartconfig_event_got_ssid_pswd_t *)event_data;

        assert(nvs_set_credentials((const char *)evt->ssid, (const char *)evt->password));

        wifi_config_t wifi_config = {0};
        memcpy(wifi_config.sta.ssid, evt->ssid, sizeof(wifi_config.sta.ssid));
        memcpy(wifi_config.sta.password, evt->password, sizeof(wifi_config.sta.password));

        ESP_ERROR_CHECK(esp_wifi_disconnect());
        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
        esp_wifi_connect();
    }
    else if (event_base == SC_EVENT && event_id == SC_EVENT_SEND_ACK_DONE)
    {
        ESP_LOGI(TAG, "Provisioning Done");
        esp_smartconfig_stop();
    }
    else
    {
        ;
    }
}

static void wifi_initialize(void)
{
    // Initialize NVS
    esp_err_t status = nvs_flash_init();
    if (status == ESP_ERR_NVS_NO_FREE_PAGES || status == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        status = nvs_flash_init();
    }
    ESP_ERROR_CHECK(status);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    assert(NULL != esp_netif_create_default_wifi_sta());

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL));

    char ssid[sizeof(((wifi_config_t *)NULL)->sta.ssid)] = {0};
    char pass[sizeof(((wifi_config_t *)NULL)->sta.password)] = {0};
    provisioning = !nvs_get_credentials(ssid, pass);

    if (provisioning)
    {
        ESP_ERROR_CHECK(esp_event_handler_register(SC_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL));
    }
    else
    {
        wifi_config_t wifi_config = {0};
        memcpy(wifi_config.sta.ssid, ssid, sizeof(ssid));
        memcpy(wifi_config.sta.password, pass, sizeof(pass));
        ESP_ERROR_CHECK(esp_wifi_set_config(ESP_IF_WIFI_STA, &wifi_config));
    }

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
}

void app_main(void)
{
    wifi_initialize();

    time_t now;
    struct tm *tminfo;
    char datetime[20] = {0};

    while (1)
    {
        now = time(NULL);
        tminfo = localtime(&now);

        // Look at: https://en.cppreference.com/w/c/chrono/strftime
        strftime(datetime, sizeof(datetime), "%Y-%m-%d %H:%M:%S", tminfo);
        printf("The current datetime: %s\n", datetime);

        vTaskDelay(pdMS_TO_TICKS(1000)); // 1 second delay
    }
}