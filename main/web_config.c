/**
 * @file web_config.c
 * @brief SoftAP, Captive Portal, mDNS config.local, lightweight HTTP server (PSRAM buffers).
 */
#include "web_config.h"
#include "bt_hid_host.h"
#include "nvs_config.h"
#include "esp_wifi.h"
#include "esp_netif.h"
#include "esp_http_server.h"
#include "mdns.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include <string.h>

static const char *TAG = "web_cfg";
static httpd_handle_t s_server = NULL;
static bool s_active = false;

/* PSRAM buffer for HTML/JSON responses to avoid internal RAM pressure. */
#define WEB_PAGE_SIZE 4096
static char *s_page_buf = NULL;

static esp_err_t root_handler(httpd_req_t *req)
{
    if (req->method != HTTP_GET) return ESP_FAIL;
    if (!s_page_buf) return ESP_FAIL;
    snprintf(s_page_buf, WEB_PAGE_SIZE,
             "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width'/>"
             "<title>Gamepad Config</title></head><body><h1>ESP32 Gamepad Config</h1>"
             "<p>Use this page to scan for BT devices, pair, and remap buttons.</p>"
             "<p><a href='/scan'>Scan for controllers</a></p>"
             "<p><a href='/paired'>View paired</a></p>"
             "</body></html>");
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, s_page_buf, strlen(s_page_buf));
    return ESP_OK;
}

static esp_err_t scan_handler(httpd_req_t *req)
{
    if (req->method != HTTP_GET) return ESP_FAIL;
    if (!s_page_buf) return ESP_FAIL;
    /* Placeholder: in full impl would run BT scan and list devices. */
    snprintf(s_page_buf, WEB_PAGE_SIZE,
             "<!DOCTYPE html><html><head><title>Scan</title></head><body>"
             "<h1>Scan</h1><p>Scan not implemented in this stub. Use paired devices from NVS.</p>"
             "<p><a href='/'>Back</a></p></body></html>");
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, s_page_buf, strlen(s_page_buf));
    return ESP_OK;
}

static esp_err_t captive_handler(httpd_req_t *req)
{
    httpd_resp_set_status(req, "302 Found");
    httpd_resp_set_hdr(req, "Location", "http://" WEB_MDNS_HOST ".local/");
    httpd_resp_send(req, NULL, 0);
    return ESP_OK;
}

// mDNS service
// mDNS service
static void start_mdns(void)
{
    if (mdns_init() != ESP_OK) return;
    mdns_hostname_set(WEB_MDNS_HOST);
    mdns_instance_name_set("ESP32 Gamepad Config");
}

static void stop_mdns(void)
{
    mdns_free();
}

bool web_config_start(void)
{
    if (s_active) return true;
    s_page_buf = heap_caps_malloc(WEB_PAGE_SIZE, MALLOC_CAP_SPIRAM);
    if (!s_page_buf)
        s_page_buf = malloc(WEB_PAGE_SIZE);
    if (!s_page_buf) {
        ESP_LOGE(TAG, "No memory for web buffer");
        return false;
    }
    esp_netif_create_default_wifi_ap();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);
    wifi_config_t ap = {
        .ap = {
            .ssid = WEB_AP_SSID,
            .ssid_len = (uint8_t)strlen(WEB_AP_SSID),
            .password = WEB_AP_PASSWORD,
            .channel = WEB_AP_CHANNEL,
            .max_connection = 4,
            .authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    esp_wifi_set_mode(WIFI_MODE_AP);
    esp_wifi_set_config(WIFI_IF_AP, &ap);
    esp_wifi_start();
    start_mdns();
    start_mdns();

    httpd_config_t httpd = HTTPD_DEFAULT_CONFIG();
    httpd.max_uri_handlers = 8;
    if (httpd_start(&s_server, &httpd) != ESP_OK) {
        web_config_stop();
        return false;
    }
    httpd_uri_t root = { .uri = "/", .method = HTTP_GET, .handler = root_handler };
    httpd_uri_t scan = { .uri = "/scan", .method = HTTP_GET, .handler = scan_handler };
    httpd_uri_t cap  = { .uri = "/generate_204", .method = HTTP_GET, .handler = captive_handler };
    httpd_register_uri_handler(s_server, &root);
    httpd_register_uri_handler(s_server, &scan);
    httpd_register_uri_handler(s_server, &cap);
    s_active = true;
    ESP_LOGI(TAG, "Config mode: SSID %s, http://" WEB_MDNS_HOST ".local/", WEB_AP_SSID);
    return true;
}

void web_config_stop(void)
{
    if (!s_active) return;
    if (s_server) {
        httpd_stop(s_server);
        s_server = NULL;
    }
    stop_mdns();
    esp_wifi_stop();
    if (s_page_buf) {
        free(s_page_buf);
        s_page_buf = NULL;
    }
    s_active = false;
}

bool web_config_is_active(void)
{
    return s_active;
}
