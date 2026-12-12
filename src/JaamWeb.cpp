#include <esp_system.h>
#include <ArduinoJson.h>
#include "JaamWeb.h"
#include "JaamLed.h"
#include "JaamSound.h"
#include "JaamLogs.h"
#include "JaamUtils.h"
#include "web_assets.h"

#define DEST_FS_USES_LITTLEFS
#include <ESP32-targz.h>

#ifdef __cplusplus
extern "C" {
#endif
// ESP32 temperature sensor function
uint8_t temprature_sens_read();
#ifdef __cplusplus
}
#endif

extern CurrentRegionMap                 currentMap;
extern uint32_t                         bgLedColors[MAX_LEDS_STRIP_BG];
extern JaamFirmwareUpdate               fwUpdate;
extern JaamHardware                     hardware;

// Maximum allowed size for backup payload (32KB)
static const size_t MAX_BACKUP_SIZE = 32768;

// Функції для тестового відтворення та оновлення прошивки
extern JaamSound                        sound;
extern void requestPlayTestMelody(int melodyId);
extern void requestPlayTestTrack(int trackId);
extern void requestFirmwareUpdate(const char* firmwareId);
extern void requestRecalculateLeds();
extern void requestAdaptColors();
extern void requestToRegenerateBgColorMap();
extern void requestWebsocketReconnect();
extern void handleReconnectWebsocket(bool resetBackoff);
extern void requestReconfigureAll();
extern void requestRebootDevice();


static String generateToken();

// Допоміжні функції для строгого парсингу
static bool parseStrictInt(const String& s, int& out) {
    if (s.length() == 0) return false;
    char* end = nullptr;
    long v = strtol(s.c_str(), &end, 10);
    if (*end != '\0') return false;
    out = (int)v;
    return true;
}

static bool parseStrictFloat(const String& s, float& out) {
    if (s.length() == 0) return false;
    char* end = nullptr;
    float v = strtof(s.c_str(), &end);
    if (*end != '\0') return false;
    out = v;
    return true;
}

// Типи значень параметрів
enum ValueType { 
    TYPE_INT, 
    TYPE_STRING, 
    TYPE_FLOAT, 
    TYPE_BOOL, 
    TYPE_SPECIAL 
};

// Маппінг параметрів з типом значення
struct ParamMapping {
    const char* name;
    Type settingType;
    ValueType valueType;
};

// Global parameter mapping array used by all parameter handlers and value builders
static const ParamMapping ALL_PARAM_MAPPINGS[] = {
    // General settings
    {"hardware", HARDWARE, TYPE_INT},
    {"home_district", HOME_DISTRICT, TYPE_INT},
    {"bg_led_mode", BG_LED_MODE, TYPE_INT},
    {"map_mode", MAP_MODE, TYPE_INT},
    {"day_start", DAY_START, TYPE_INT},
    {"night_start", NIGHT_START, TYPE_INT},
    {"min_of_silence", MIN_OF_SILENCE, TYPE_BOOL},
    {"logs_enabled", LOGS_ENABLED, TYPE_BOOL},
    {"time_zone", TIME_ZONE, TYPE_INT},
    {"device_name", DEVICE_NAME, TYPE_STRING},
    {"device_description", DEVICE_DESCRIPTION, TYPE_STRING},
    
    // Firmware
    {"new_fw_notification", NEW_FW_NOTIFICATION, TYPE_BOOL},
    {"fw_update_channel", FW_UPDATE_CHANNEL, TYPE_INT},
    {"firmware_id", UNKNOWN, TYPE_SPECIAL},
    
    // Display
    {"display_model", DISPLAY_MODEL, TYPE_INT},
    {"display_height", DISPLAY_HEIGHT, TYPE_INT},
    {"display_rotation", DISPLAY_ROTATION, TYPE_INT},
    {"invert_display", INVERT_DISPLAY, TYPE_BOOL},
    {"display_mode", DISPLAY_MODE, TYPE_INT},
    {"display_mode_time", DISPLAY_MODE_TIME, TYPE_INT},
    {"toggle_mode_weather", TOGGLE_MODE_WEATHER, TYPE_BOOL},
    {"toggle_mode_energy", TOGGLE_MODE_ENERGY, TYPE_BOOL},
    {"toggle_mode_radiation", TOGGLE_MODE_RADIATION, TYPE_BOOL},
    {"toggle_mode_microclimate", TOGGLE_MODE_MICROCLIMATE, TYPE_BOOL},
    {"display_off_at_night", DISPLAY_OFF_AT_NIGHT, TYPE_BOOL},
    {"clock_font", CLOCK_FONT, TYPE_INT},
    {"display_alert_message_time", DISPLAY_ALERT_MESSAGE_TIME, TYPE_INT},
    
    // Network
    {"broadcast_name", BROADCAST_NAME, TYPE_STRING},
    {"ws_server_host", WS_SERVER_HOST, TYPE_STRING},
    {"ws_server_port", WS_SERVER_PORT, TYPE_INT},
    {"ntp_host", NTP_HOST, TYPE_STRING},
    {"api_enabled", API_ENABLED, TYPE_BOOL},
    {"api_port", API_PORT, TYPE_INT},
    {"web_auth_enabled", WEB_AUTH_ENABLED, TYPE_BOOL},
    {"web_login", WEB_LOGIN, TYPE_STRING},
    {"web_password", WEB_PASSWORD, TYPE_STRING},

    // Hardware
    {"main_led_pin", MAIN_LED_PIN, TYPE_INT},
    {"main_led_count", MAIN_LED_COUNT, TYPE_INT},
    {"main_led_color_format", MAIN_LED_COLOR_FORMAT, TYPE_INT},
    {"main_led_frequency", MAIN_LED_FREQUENCY, TYPE_INT},
    {"bg_led_pin", BG_LED_PIN, TYPE_INT},
    {"bg_led_count", BG_LED_COUNT, TYPE_INT},
    {"bg_led_color_format", BG_LED_COLOR_FORMAT, TYPE_INT},
    {"bg_led_frequency", BG_LED_FREQUENCY, TYPE_INT},
    {"service_led_pin", SERVICE_LED_PIN, TYPE_INT},
    {"service_led_color_format", SERVICE_LED_COLOR_FORMAT, TYPE_INT},
    {"service_led_frequency", SERVICE_LED_FREQUENCY, TYPE_INT},
    {"button_1_pin", BUTTON_1_PIN, TYPE_INT},
    {"button_1_touch", USE_TOUCH_BUTTON_1, TYPE_BOOL},
    {"button_1_mode", BUTTON_1_MODE, TYPE_INT},
    {"button_1_mode_long", BUTTON_1_MODE_LONG, TYPE_INT},
    {"button_2_pin", BUTTON_2_PIN, TYPE_INT},
    {"button_2_touch", USE_TOUCH_BUTTON_2, TYPE_BOOL},
    {"button_2_mode", BUTTON_2_MODE, TYPE_INT},
    {"button_2_mode_long", BUTTON_2_MODE_LONG, TYPE_INT},
    {"button_3_pin", BUTTON_3_PIN, TYPE_INT},
    {"button_3_touch", USE_TOUCH_BUTTON_3, TYPE_BOOL},
    {"button_3_mode", BUTTON_3_MODE, TYPE_INT},
    {"button_3_mode_long", BUTTON_3_MODE_LONG, TYPE_INT},
    {"buzzer_pin", BUZZER_PIN, TYPE_INT},
    {"df_rx_pin", DF_RX_PIN, TYPE_INT},
    {"df_tx_pin", DF_TX_PIN, TYPE_INT},
    {"enable_battery", ENABLE_BATTERY_MONITORING, TYPE_BOOL},
    {"battery_pin", BATTERY_PIN, TYPE_INT},
    {"brightness_min", BRIGHTNESS_MIN, TYPE_INT},
    {"brightness_max", BRIGHTNESS_MAX, TYPE_INT},
    {"brightness_max_accept", BRIGHTNESS_MAX_ACCEPT, TYPE_BOOL},
    
    // Siren
    {"alert_clear_pin_mode", ALERT_CLEAR_PIN_MODE, TYPE_INT},
    {"alert_pin", ALERT_PIN, TYPE_INT},
    {"clear_pin", CLEAR_PIN, TYPE_INT},
    {"alert_clear_pin_time", ALERT_CLEAR_PIN_TIME, TYPE_INT},
    {"alert_pin_active_level", ALERT_PIN_ACTIVE_LEVEL, TYPE_INT},
    {"restore_siren_state_on_startup", RESTORE_SIREN_STATE_ON_STARTUP, TYPE_BOOL},
    {"alert_clear_pin_mode_2", ALERT_CLEAR_PIN_MODE_2, TYPE_INT},
    {"alert_pin_2", ALERT_PIN_2, TYPE_INT},
    {"clear_pin_2", CLEAR_PIN_2, TYPE_INT},
    {"alert_clear_pin_time_2", ALERT_CLEAR_PIN_TIME_2, TYPE_INT},
    {"alert_pin_active_level_2", ALERT_PIN_ACTIVE_LEVEL_2, TYPE_INT},
    {"restore_siren_state_on_startup_2", RESTORE_SIREN_STATE_ON_STARTUP_2, TYPE_BOOL},
    
    // Climate
    {"weather_min_temp", WEATHER_MIN_TEMP, TYPE_INT},
    {"weather_max_temp", WEATHER_MAX_TEMP, TYPE_INT},
    {"weather_auto_bounds", WEATHER_AUTO_BOUNDS, TYPE_BOOL},
    {"radiation_max", RADIATION_MAX, TYPE_INT},
    {"temp_correction", TEMP_CORRECTION, TYPE_FLOAT},
    {"hum_correction", HUM_CORRECTION, TYPE_FLOAT},
    {"pressure_correction", PRESSURE_CORRECTION, TYPE_FLOAT},
    
    // Animations
    {"enable_sync_animations", ENABLE_SYNC_ANIMATIONS, TYPE_BOOL},
    {"enable_animation_preview", ENABLE_ANIMATION_PREVIEW, TYPE_BOOL},
    {"enable_home_alert_animation", ENABLE_HOME_ALERT_ANIMATION, TYPE_BOOL},
    {"home_alert_animation_time", HOME_ALERT_ANIMATION_TIME, TYPE_INT},
    {"alert_on_animation", ANIMATION_ALERT_ON_TYPE, TYPE_INT},
    {"alert_off_animation", ANIMATION_ALERT_OFF_TYPE, TYPE_INT},
    {"drone_animation", ANIMATION_DRONE_TYPE, TYPE_INT},
    {"recon_drone_animation", ANIMATION_RECON_DRONE_TYPE, TYPE_INT},
    {"missile_animation", ANIMATION_MISSILE_TYPE, TYPE_INT},
    {"kab_animation", ANIMATION_KAB_TYPE, TYPE_INT},
    {"ballistic_animation", ANIMATION_BALLISTIC_TYPE, TYPE_INT},
    {"explosion_animation", ANIMATION_EXPLOSION_TYPE, TYPE_INT},
    {"alert_on_time", ALERT_ON_TIME, TYPE_INT},
    {"alert_off_time", ALERT_OFF_TIME, TYPE_INT},
    {"drone_time", DRONE_TIME, TYPE_INT},
    {"recon_drone_time", RECON_DRONE_TIME, TYPE_INT},
    {"missile_time", MISSILE_TIME, TYPE_INT},
    {"kab_time", KAB_TIME, TYPE_INT},
    {"ballistic_time", BALLISTIC_TIME, TYPE_INT},
    {"explosion_time", EXPLOSION_TIME, TYPE_INT},
    {"alert_on_cycle", ANIMATION_ALERT_ON_CYCLE_TIME, TYPE_INT},
    {"alert_off_cycle", ANIMATION_ALERT_OFF_CYCLE_TIME, TYPE_INT},
    {"drone_cycle", ANIMATION_DRONE_CYCLE_TIME, TYPE_INT},
    {"recon_drone_cycle", ANIMATION_RECON_DRONE_CYCLE_TIME, TYPE_INT},
    {"missile_cycle", ANIMATION_MISSILE_CYCLE_TIME, TYPE_INT},
    {"kab_cycle", ANIMATION_KAB_CYCLE_TIME, TYPE_INT},
    {"ballistic_cycle", ANIMATION_BALLISTIC_CYCLE_TIME, TYPE_INT},
    {"explosion_cycle", ANIMATION_EXPLOSION_CYCLE_TIME, TYPE_INT},
    {"color_alert", COLOR_ALERT, TYPE_STRING},
    {"color_clear", COLOR_CLEAR, TYPE_STRING},
    {"color_explosion", COLOR_EXPLOSION, TYPE_STRING},
    {"color_missiles", COLOR_MISSILES, TYPE_STRING},
    {"color_drones", COLOR_DRONES, TYPE_STRING},
    {"color_recon_drones", COLOR_RECON_DRONES, TYPE_STRING},
    {"color_kab", COLOR_KABS, TYPE_STRING},
    {"color_ballistic", COLOR_BALLISTIC, TYPE_STRING},
    {"color_home", COLOR_HOME_DISTRICT, TYPE_STRING},
    {"color_bg", COLOR_BG, TYPE_STRING},
    {"color_lamp", COLOR_LAMP, TYPE_STRING},

    // Energy system status colors
    {"energy_color_sufficient", ENERGY_COLOR_SUFFICIENT, TYPE_STRING},
    {"energy_color_insufficient", ENERGY_COLOR_INSUFFICIENT, TYPE_STRING},
    {"energy_color_outage", ENERGY_COLOR_OUTAGE, TYPE_STRING},
    {"energy_color_significant_shortage", ENERGY_COLOR_SIGNIFICANT_SHORTAGE, TYPE_STRING},
    {"energy_color_unknown", ENERGY_COLOR_UNKNOWN, TYPE_STRING},
    {"radiation_color_unknown", RADIATION_COLOR_UNKNOWN, TYPE_STRING},

    // Brightness
    {"brightness_mode", BRIGHTNESS_MODE, TYPE_INT},
    {"night_mode_light_threshold", NIGHT_MODE_LIGHT_THRESHOLD, TYPE_INT},
    {"brightness", BRIGHTNESS, TYPE_INT},
    {"brightness_day", BRIGHTNESS_DAY, TYPE_INT},
    {"brightness_night", BRIGHTNESS_NIGHT, TYPE_INT},
    {"brightness_alert", BRIGHTNESS_ALERT, TYPE_INT},
    {"brightness_clear", BRIGHTNESS_CLEAR, TYPE_INT},
    {"brightness_explosion", BRIGHTNESS_EXPLOSION, TYPE_INT},
    {"brightness_missiles", BRIGHTNESS_MISSILES, TYPE_INT},
    {"brightness_drones", BRIGHTNESS_DRONES, TYPE_INT},
    {"brightness_recon_drones", BRIGHTNESS_RECON_DRONES, TYPE_INT},
    {"brightness_kabs", BRIGHTNESS_KABS, TYPE_INT},
    {"brightness_ballistic", BRIGHTNESS_BALLISTIC, TYPE_INT},
    {"brightness_home_district", BRIGHTNESS_HOME_DISTRICT, TYPE_INT},
    {"bind_home_district_brightness", BIND_HOME_DISTRICT_BRIGHTNESS, TYPE_BOOL},
    {"brightness_bg", BRIGHTNESS_BG, TYPE_INT},
    {"bind_bg_brightness", BIND_BG_BRIGHTNESS, TYPE_BOOL},
    {"brightness_lamp", BRIGHTNESS_LAMP, TYPE_INT},
    {"brightness_service", BRIGHTNESS_SERVICE, TYPE_INT},
    {"brightness_animation_end", BRIGHTNESS_ANIMATION_END, TYPE_INT},
    
    // Alerts
    {"enable_kabs", ENABLE_KABS, TYPE_BOOL},
    {"enable_missiles", ENABLE_MISSILES, TYPE_BOOL},
    {"enable_drones", ENABLE_DRONES, TYPE_BOOL},
    {"enable_recon_drones", ENABLE_RECON_DRONES, TYPE_BOOL},
    {"enable_ballistic", ENABLE_BALLISTIC, TYPE_BOOL},
    {"enable_explosions", ENABLE_EXPLOSIONS, TYPE_BOOL},
    
    // Sound
    {"sound_source", SOUND_SOURCE, TYPE_INT},
    {"melody_volume_day", MELODY_VOLUME_DAY, TYPE_INT},
    {"melody_volume_night", MELODY_VOLUME_NIGHT, TYPE_INT},
    {"df_max_volume", DF_MAX_VOLUME, TYPE_INT},
    {"sound_on_alert", SOUND_ON_ALERT, TYPE_BOOL},
    {"sound_on_alert_end", SOUND_ON_ALERT_END, TYPE_BOOL},
    {"sound_on_explosion", SOUND_ON_EXPLOSION, TYPE_BOOL},
    {"sound_on_drones", SOUND_ON_DRONES, TYPE_BOOL},
    {"sound_on_recon_drones", SOUND_ON_RECON_DRONES, TYPE_BOOL},
    {"sound_on_missiles", SOUND_ON_MISSILES, TYPE_BOOL},
    {"sound_on_kabs", SOUND_ON_KABS, TYPE_BOOL},
    {"sound_on_ballistic", SOUND_ON_BALLISTIC, TYPE_BOOL},
    {"sound_on_every_hour", SOUND_ON_EVERY_HOUR, TYPE_BOOL},
    {"sound_on_button_click", SOUND_ON_BUTTON_CLICK, TYPE_BOOL},
    {"sound_on_min_of_sl", SOUND_ON_MIN_OF_SL, TYPE_BOOL},
    {"mute_sound_on_night", MUTE_SOUND_ON_NIGHT, TYPE_BOOL},
    {"ignore_mute_on_alert", IGNORE_MUTE_ON_ALERT, TYPE_BOOL},
    {"melody_on_alert", MELODY_ON_ALERT, TYPE_INT},
    {"melody_on_alert_end", MELODY_ON_ALERT_END, TYPE_INT},
    {"melody_on_explosion", MELODY_ON_EXPLOSION, TYPE_INT},
    {"melody_on_drones", MELODY_ON_DRONES, TYPE_INT},
    {"melody_on_recon_drones", MELODY_ON_RECON_DRONES, TYPE_INT},
    {"melody_on_missiles", MELODY_ON_MISSILES, TYPE_INT},
    {"melody_on_kabs", MELODY_ON_KABS, TYPE_INT},
    {"melody_on_ballistic", MELODY_ON_BALLISTIC, TYPE_INT},
    {"track_on_alert", TRACK_ON_ALERT, TYPE_INT},
    {"track_on_alert_end", TRACK_ON_ALERT_END, TYPE_INT},
    {"track_on_alert_low", TRACK_ON_ALERT_LOW, TYPE_INT},
    {"track_on_explosion", TRACK_ON_EXPLOSION, TYPE_INT},
    {"track_on_drones", TRACK_ON_DRONES, TYPE_INT},
    {"track_on_recon_drones", TRACK_ON_RECON_DRONES, TYPE_INT},
    {"track_on_missiles", TRACK_ON_MISSILES, TYPE_INT},
    {"track_on_kabs", TRACK_ON_KABS, TYPE_INT},
    {"track_on_ballistic", TRACK_ON_BALLISTIC, TYPE_INT},
    {"track_clock_beep", TRACK_CLOCK_BEEP, TYPE_INT},
    {"track_clock_tick", TRACK_CLOCK_TICK, TYPE_INT},
    {"track_ua_anthem", TRACK_UA_ANTHEM, TYPE_INT},
    
    // Low-level air alert (bit 11)
    {"alert_low_animation", ANIMATION_ALERT_LOW_TYPE, TYPE_INT},
    {"alert_low_time", ALERT_LOW_TIME, TYPE_INT},
    {"alert_low_cycle", ANIMATION_ALERT_LOW_CYCLE_TIME, TYPE_INT},
    {"color_alert_low", COLOR_ALERT_LOW, TYPE_STRING},
    {"brightness_alert_low", BRIGHTNESS_ALERT_LOW, TYPE_INT},
    {"sound_on_alert_low", SOUND_ON_ALERT_LOW, TYPE_BOOL},
    {"melody_on_alert_low", MELODY_ON_ALERT_LOW, TYPE_INT},

    // Legacy/unused parameters for compatibility
    {"district_mode_kyiv", DISTRICT_MODE_KYIV, TYPE_INT},
    {"district_mode_kharkiv", DISTRICT_MODE_KHARKIV, TYPE_INT},
    {"district_mode_zp", DISTRICT_MODE_ZP, TYPE_INT},
    {"kyiv_led", KYIV_LED, TYPE_BOOL},
};

void sendLargeJson(WebServer* server, const String& json) {
    size_t jsonLen = json.length();
    LOG.printf("[WEB] Sending JSON, size: %d bytes\n", jsonLen);
    
    server->send(200, "application/json", json);
    if (server->client().connected()) {
        server->client().flush();
    }
}

void sendCompressedJson(WebServer* server, const String& json) {
    size_t jsonLen = json.length();
    uint8_t* compressedBytes = nullptr;
    
    // Compress using ESP32-targz LZPacker
    size_t compressedSize = LZPacker::compress((uint8_t*)json.c_str(), jsonLen, &compressedBytes);
    
    if (compressedSize == 0 || compressedBytes == nullptr) {
        LOG.printf("[WEB] Compression failed, sending uncompressed\n");
        if (compressedBytes) free(compressedBytes);
        sendLargeJson(server, json);
        return;
    }
    
    float ratio = (1.0f - (float)compressedSize / (float)jsonLen) * 100.0f;
    // LOG.printf("[WEB] Compressed JSON: %d -> %d bytes (%.1f%% reduction)\n", jsonLen, compressedSize, ratio);
    
    // Send compressed data
    server->sendHeader("Content-Encoding", "gzip");
    server->setContentLength(compressedSize);
    server->send(200, "application/json", "");
    
    WiFiClient client = server->client();
    if (client && client.connected()) {
        client.write(compressedBytes, compressedSize);
        client.flush();
    }
    
    free(compressedBytes);
}

void sendCompressedHtml(WebServer* server, const String& html) {
    size_t htmlLen = html.length();
    uint8_t* compressedBytes = nullptr;
    
    // Compress using ESP32-targz LZPacker
    size_t compressedSize = LZPacker::compress((uint8_t*)html.c_str(), htmlLen, &compressedBytes);
    
    if (compressedSize == 0 || compressedBytes == nullptr) {
        LOG.printf("[WEB] HTML compression failed, sending uncompressed\n");
        if (compressedBytes) free(compressedBytes);
        server->send(200, "text/html", html);
        return;
    }
    
    float ratio = (1.0f - (float)compressedSize / (float)htmlLen) * 100.0f;
    // LOG.printf("[WEB] Compressed HTML: %d -> %d bytes (%.1f%% reduction)\n", htmlLen, compressedSize, ratio);
    
    // Send compressed data
    server->sendHeader("Content-Encoding", "gzip");
    server->setContentLength(compressedSize);
    server->send(200, "text/html", "");
    
    WiFiClient client = server->client();
    if (client && client.connected()) {
        client.write(compressedBytes, compressedSize);
        client.flush();
    }
    
    free(compressedBytes);
}


void JaamWeb::setSettings(JaamSettings* settings) {
    this->settings = settings;
}

void JaamWeb::setStorage(JaamStorage* storage) {
    this->storage = storage;
}

void JaamWeb::setWifi(JaamWifi* wifi) {
    this->wifi = wifi;
}

void JaamWeb::setDeviceInfo(const char* chipId, const char* fwVersion) {
    this->chipId = chipId;
    this->fwVersion = fwVersion;
}

String JaamWeb::getMeta() {
    return R"HTML(
<meta charset='UTF-8'>
<meta name='viewport' content='width=device-width, initial-scale=1'>
<meta name='mobile-web-app-capable' content='yes' />
<meta name='application-name' content='JAAM' />
<meta name='msapplication-starturl' content='/' />
<meta name='apple-mobile-web-app-capable' content='yes' />
<meta name='apple-mobile-web-app-title' content='JAAM'>
<meta name='apple-mobile-web-app-status-bar-style' content='black-translucent' />
<link rel='shortcut icon' href='favicon.png'>
<link rel='apple-touch-icon' href='apple-touch-icon.png'>
)HTML";
}

void JaamWeb::handleCss() {
    // Cache for 24 hours with hash-based ETag
    String etag = "\"" + String(styles_css_hash) + "\"";
    server.sendHeader("Cache-Control", "public, max-age=86400");
    server.sendHeader("ETag", etag);
    
    // Check If-None-Match for 304 Not Modified
    if (server.hasHeader("If-None-Match")) {
        String clientEtag = server.header("If-None-Match");
        if (clientEtag == etag) {
            server.send(304);
            return;
        }
    }
    
    // Send pre-compressed gzip data
    WiFiClient client = server.client();
    if (!client || !client.connected()) {
        return;
    }
    
    server.sendHeader("Content-Encoding", "gzip");
    server.setContentLength(styles_css_gz_len);
    server.send_P(200, "text/css", (const char*)styles_css_gz, styles_css_gz_len);
}

void JaamWeb::handleJs() {
    // Cache for 24 hours with hash-based ETag
    String etag = "\"" + String(scripts_js_hash) + "\"";
    server.sendHeader("Cache-Control", "public, max-age=86400");
    server.sendHeader("ETag", etag);
    
    // Check If-None-Match for 304 Not Modified
    if (server.hasHeader("If-None-Match")) {
        String clientEtag = server.header("If-None-Match");
        if (clientEtag == etag) {
            server.send(304);
            return;
        }
    }
    
    // Send pre-compressed gzip data
    WiFiClient client = server.client();
    if (!client || !client.connected()) {
        return;
    }
    
    server.sendHeader("Content-Encoding", "gzip");
    server.setContentLength(scripts_js_gz_len);
    server.send_P(200, "application/javascript", (const char*)scripts_js_gz, scripts_js_gz_len);
}

void JaamWeb::handleMapEditorCss() {
    // Cache for 24 hours with hash-based ETag
    String etag = "\"" + String(map_editor_css_hash) + "\"";
    server.sendHeader("Cache-Control", "public, max-age=86400");
    server.sendHeader("ETag", etag);
    
    // Check If-None-Match for 304 Not Modified
    if (server.hasHeader("If-None-Match")) {
        String clientEtag = server.header("If-None-Match");
        if (clientEtag == etag) {
            server.send(304);
            return;
        }
    }
    
    // Send pre-compressed gzip data
    WiFiClient client = server.client();
    if (!client || !client.connected()) {
        return;
    }
    
    server.sendHeader("Content-Encoding", "gzip");
    server.setContentLength(map_editor_css_gz_len);
    server.send_P(200, "text/css", (const char*)map_editor_css_gz, map_editor_css_gz_len);
}

void JaamWeb::handleMapEditorJs() {
    // Cache for 24 hours with hash-based ETag
    String etag = "\"" + String(map_editor_js_hash) + "\"";
    server.sendHeader("Cache-Control", "public, max-age=86400");
    server.sendHeader("ETag", etag);
    
    // Check If-None-Match for 304 Not Modified
    if (server.hasHeader("If-None-Match")) {
        String clientEtag = server.header("If-None-Match");
        if (clientEtag == etag) {
            server.send(304);
            return;
        }
    }
    
    // Send pre-compressed gzip data
    WiFiClient client = server.client();
    if (!client || !client.connected()) {
        return;
    }
    
    server.sendHeader("Content-Encoding", "gzip");
    server.setContentLength(map_editor_js_gz_len);
    server.send_P(200, "application/javascript", (const char*)map_editor_js_gz, map_editor_js_gz_len);
}

void JaamWeb::handleBgColorEditorCss() {
    // Cache for 24 hours with hash-based ETag
    String etag = "\"" + String(bg_color_editor_css_hash) + "\"";
    server.sendHeader("Cache-Control", "public, max-age=86400");
    server.sendHeader("ETag", etag);
    
    // Check If-None-Match for 304 Not Modified
    if (server.hasHeader("If-None-Match")) {
        String clientEtag = server.header("If-None-Match");
        if (clientEtag == etag) {
            server.send(304);
            return;
        }
    }
    
    // Send pre-compressed gzip data
    WiFiClient client = server.client();
    if (!client || !client.connected()) {
        return;
    }
    
    server.sendHeader("Content-Encoding", "gzip");
    server.setContentLength(bg_color_editor_css_gz_len);
    server.send_P(200, "text/css", (const char*)bg_color_editor_css_gz, bg_color_editor_css_gz_len);
}

void JaamWeb::handleBgColorEditorJs() {
    // Cache for 24 hours with hash-based ETag
    String etag = "\"" + String(bg_color_editor_js_hash) + "\"";
    server.sendHeader("Cache-Control", "public, max-age=86400");
    server.sendHeader("ETag", etag);
    
    // Check If-None-Match for 304 Not Modified
    if (server.hasHeader("If-None-Match")) {
        String clientEtag = server.header("If-None-Match");
        if (clientEtag == etag) {
            server.send(304);
            return;
        }
    }
    
    // Send pre-compressed gzip data
    WiFiClient client = server.client();
    if (!client || !client.connected()) {
        return;
    }
    
    server.sendHeader("Content-Encoding", "gzip");
    server.setContentLength(bg_color_editor_js_gz_len);
    server.send_P(200, "application/javascript", (const char*)bg_color_editor_js_gz, bg_color_editor_js_gz_len);
}


void JaamWeb::handleColorParameter() {
    if (!validateMutatingRequest()) return;
    if (!server.hasArg("name") || !server.hasArg("value")) {
        server.send(400, "text/plain", "Missing parameters");
        return;
    }

    setCrossOrigin();
    String name = server.arg("name");
    String value = server.arg("value");
    const char* valuePtr = value.c_str();

    // Use global parameter mappings
    Type settingType = UNKNOWN;
    for (const auto& mapping : ALL_PARAM_MAPPINGS) {
        if (name == mapping.name) {
            settingType = mapping.settingType;
            break;
        }
    }

    if (settingType == UNKNOWN) {
        LOG.printf("[WEB] Unknown color parameter: %s\n", name.c_str());
        server.send(400, "application/json", "{\"error\":\"Unknown parameter\"}");
        return;
    }

    // Валідація формату #RRGGBB
    if (value.length() != 7 || value[0] != '#') {
        LOG.printf("[WEB] Invalid color format for %s (settingType: %d): '%s' - must be #RRGGBB\n", 
                   name.c_str(), settingType, valuePtr);
        server.send(400, "application/json", "{\"error\":\"Invalid color format, expected #RRGGBB\"}");
        return;
    }
    for (int i = 1; i < 7; i++) {
        char c = value[i];
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f'))) {
            LOG.printf("[WEB] Invalid hex character in color for %s (settingType: %d): '%s' at position %d\n", 
                       name.c_str(), settingType, valuePtr, i);
            server.send(400, "application/json", "{\"error\":\"Invalid hex character in color\"}");
            return;
        }
    }

    // Зберігаємо та перевіряємо результат
    bool success = settings->saveString(settingType, valuePtr);
    LOG.printf("[WEB] Setting %s: raw=%s (success: %d)\n", name.c_str(), valuePtr, success);

    if (success) {
        server.send(200, "text/plain", "OK");
    } else {
        LOG.printf("[WEB] Failed to save color setting %s\n", name.c_str());
        server.send(400, "application/json", "{\"error\":\"Failed to save setting\"}");
    }
}

void JaamWeb::handleParameter() {
    if (!validateMutatingRequest()) return;
    if (!server.hasArg("name") || !server.hasArg("value")) {
        server.send(400, "text/plain", "Missing parameters");
        return;
    }

    setCrossOrigin();
    String name = server.arg("name");
    String value = server.arg("value");
    const char* valuePtr = value.c_str();

    // Use global parameter mappings
    Type settingType = UNKNOWN;
    ValueType valueType = TYPE_INT;
    
    for (const auto& mapping : ALL_PARAM_MAPPINGS) {
        if (name == mapping.name) {
            settingType = mapping.settingType;
            valueType = mapping.valueType;
            break;
        }
    }

    if (settingType == UNKNOWN && valueType != TYPE_SPECIAL) {
        LOG.printf("[WEB] Unknown parameter: %s\n", name.c_str());
        server.send(400, "application/json", "{\"error\":\"Unknown parameter\"}");
        return;
    }

    // Обробка спеціальних випадків
    if (valueType == TYPE_SPECIAL) {
        if (name == "firmware_id") {
            LOG.printf("[WEB] Setting firmware_id: %s\n", valuePtr);
            requestFirmwareUpdate(valuePtr);
            server.send(200, "text/plain", "OK");
            return;
        }
    }

    // Викликаємо відповідний save метод
    bool success = false;
    
    switch (valueType) {
        case TYPE_INT: {
            int intValue;
            if (!parseStrictInt(value, intValue)) {
                LOG.printf("[WEB] Invalid integer value for %s (settingType: %d): '%s'\n", 
                           name.c_str(), settingType, valuePtr);
                server.send(400, "application/json", "{\"error\":\"Invalid integer value\"}");
                return;
            }
            
            success = settings->saveInt(settingType, intValue);
            LOG.printf("[WEB] Setting %s: %d (success: %d)\n", name.c_str(), intValue, success);
            
            // Додаткові дії для мелодій
            if (success && (settingType == MELODY_ON_ALERT || settingType == MELODY_ON_ALERT_END ||
                settingType == MELODY_ON_ALERT_LOW ||
                settingType == MELODY_ON_EXPLOSION || settingType == MELODY_ON_DRONES ||
                settingType == MELODY_ON_MISSILES || settingType == MELODY_ON_KABS ||
                settingType == MELODY_ON_BALLISTIC || settingType == MELODY_ON_RECON_DRONES)) {
                requestPlayTestMelody(intValue);
            }
            if (success && (settingType == TRACK_ON_ALERT || settingType == TRACK_ON_ALERT_END ||
                settingType == TRACK_ON_EXPLOSION || settingType == TRACK_ON_DRONES ||
                settingType == TRACK_ON_MISSILES || settingType == TRACK_ON_KABS ||
                settingType == TRACK_ON_BALLISTIC || settingType == TRACK_ON_RECON_DRONES ||
                settingType == TRACK_ON_ALERT_LOW || settingType == TRACK_CLOCK_BEEP ||
                settingType == TRACK_CLOCK_TICK || settingType == TRACK_UA_ANTHEM)) {
                requestPlayTestTrack(intValue);
            }
            break;
        }
            
        case TYPE_BOOL: {
            int intValue;
            if (!parseStrictInt(value, intValue)) {
                LOG.printf("[WEB] Invalid boolean value for %s (settingType: %d): '%s'\n", 
                           name.c_str(), settingType, valuePtr);
                server.send(400, "application/json", "{\"error\":\"Invalid boolean value\"}");
                return;
            }
            
            success = settings->saveBool(settingType, intValue != 0);
            LOG.printf("[WEB] Setting %s: %d (success: %d)\n", name.c_str(), intValue != 0, success);

            if (success && settingType == WEB_AUTH_ENABLED) {
                if (intValue != 0) {
                    // Always issue a fresh session so stale cookies from a previous
                    // auth period cannot be replayed after re-enabling auth
                    sessionToken = generateToken();
                    server.sendHeader("Set-Cookie", "session=" + sessionToken + "; HttpOnly; SameSite=Lax; Path=/");
                    recoveryToken = generateToken();
                    LOG.printf("[WEB] Recovery token: %s\n", recoveryToken.c_str());
                } else {
                    sessionToken.clear();
                    server.sendHeader("Set-Cookie", "session=; HttpOnly; SameSite=Lax; Path=/; Max-Age=0");
                    recoveryToken.clear();
                }
            }
            break;
        }
            
        case TYPE_FLOAT: {
            float floatValue;
            if (!parseStrictFloat(value, floatValue)) {
                LOG.printf("[WEB] Invalid float value for %s (settingType: %d): '%s'\n", 
                           name.c_str(), settingType, valuePtr);
                server.send(400, "application/json", "{\"error\":\"Invalid float value\"}");
                return;
            }
            
            success = settings->saveFloat(settingType, floatValue);
            LOG.printf("[WEB] Setting %s: %.2f (success: %d)\n", name.c_str(), floatValue, success);
            break;
        }
            
        case TYPE_STRING:
            success = settings->saveString(settingType, valuePtr);
            LOG.printf("[WEB] Setting %s: %s (success: %d)\n", name.c_str(), valuePtr, success);
            break;
            
        default:
            success = false;
            break;
    }

    if (success) {
        server.send(200, "text/plain", "OK");
    } else {
        LOG.printf("[WEB] Failed to save setting %s\n", name.c_str());
        server.send(400, "application/json", "{\"error\":\"Failed to save setting\"}");
    }
}

void JaamWeb::handleTextParameter() {
    if (!validateMutatingRequest()) return;
    if (!server.hasArg("name") || !server.hasArg("value")) {
        server.send(400, "text/plain", "Missing parameters");
        return;
    }

    setCrossOrigin();
    String name = server.arg("name");
    String value = server.arg("value");
    const char* valuePtr = value.c_str();

    // Use global parameter mappings
    Type settingType = UNKNOWN;
    ValueType valueType = TYPE_INT;
    
    for (const auto& mapping : ALL_PARAM_MAPPINGS) {
        if (name == mapping.name) {
            settingType = mapping.settingType;
            valueType = mapping.valueType;
            break;
        }
    }

    if (settingType == UNKNOWN) {
        LOG.printf("[WEB] Unknown parameter: %s\n", name.c_str());
        server.send(400, "application/json", "{\"error\":\"Unknown parameter\"}");
        return;
    }

    // Викликаємо відповідний save метод (валідація викликається всередині save*)
    bool success = false;
    switch (valueType) {
        case TYPE_INT:
            success = settings->saveInt(settingType, value.toInt());
            LOG.printf("[WEB] Setting %s: %d (success: %d)\n", name.c_str(), value.toInt(), success);
            break;
        case TYPE_STRING:
            if (settingType == WEB_PASSWORD && value.length() > 0) {
                bool hasUpper = false, hasLower = false, hasDigit = false;
                size_t charCount = 0;
                const char* s = value.c_str();
                while (*s) {
                    unsigned char b = (unsigned char)*s;
                    uint32_t cp;
                    if (b < 0x80) {
                        cp = b; s += 1;
                    } else if (b < 0xE0 && s[1]) {
                        cp = ((uint32_t)(b & 0x1F) << 6) | ((unsigned char)s[1] & 0x3F);
                        s += 2;
                    } else if (b < 0xF0 && s[1] && s[2]) {
                        cp = ((uint32_t)(b & 0x0F) << 12) | (((unsigned char)s[1] & 0x3F) << 6) | ((unsigned char)s[2] & 0x3F);
                        s += 3;
                    } else {
                        s += (b < 0xF8 && s[1] && s[2] && s[3]) ? 4 : 1;
                        charCount++; continue;
                    }
                    charCount++;
                    if (cp < 0x80) {
                        if (isupper((unsigned char)cp)) hasUpper = true;
                        else if (islower((unsigned char)cp)) hasLower = true;
                        else if (isdigit((unsigned char)cp)) hasDigit = true;
                    } else if ((cp >= 0x0400 && cp <= 0x042F) || (cp >= 0x00C0 && cp <= 0x00D6) || (cp >= 0x00D8 && cp <= 0x00DE)) {
                        hasUpper = true;
                    } else if ((cp >= 0x0430 && cp <= 0x045F) || (cp >= 0x00E0 && cp <= 0x00F6) || (cp >= 0x00F8 && cp <= 0x00FF)) {
                        hasLower = true;
                    }
                }
                String details = "";
                if (charCount < 8)  details += (details.isEmpty() ? "" : ",") + String("\"min 8 characters\"");
                if (!hasUpper)      details += (details.isEmpty() ? "" : ",") + String("\"missing uppercase letter\"");
                if (!hasLower)      details += (details.isEmpty() ? "" : ",") + String("\"missing lowercase letter\"");
                if (!hasDigit)      details += (details.isEmpty() ? "" : ",") + String("\"missing digit\"");
                if (!details.isEmpty()) {
                    server.send(400, "application/json", "{\"error\":\"Password too weak\",\"details\":[" + details + "]}");
                    return;
                }
            }
            success = settings->saveString(settingType, valuePtr);
            LOG.printf("[WEB] Setting %s: %s (success: %d)\n", name.c_str(),
                settingType == WEB_PASSWORD ? "<redacted>" : valuePtr, success);
            break;
        case TYPE_FLOAT:
            success = settings->saveFloat(settingType, value.toFloat());
            LOG.printf("[WEB] Setting %s: %.2f (success: %d)\n", name.c_str(), value.toFloat(), success);
            break;
        case TYPE_BOOL:
            success = settings->saveBool(settingType, value.toInt() != 0);
            LOG.printf("[WEB] Setting %s: %d (success: %d)\n", name.c_str(), value.toInt() != 0, success);
            break;
    }

    if (success) {
        server.send(200, "text/plain", "OK");
    } else {
        LOG.printf("[WEB] Failed to save setting %s\n", name.c_str());
        server.send(400, "application/json", "{\"error\":\"Failed to save setting\"}");
    }
}

void JaamWeb::setCrossOrigin() {
    server.sendHeader(F("Access-Control-Allow-Origin"), F("*"));
    server.sendHeader(F("Access-Control-Max-Age"), F("600"));
    server.sendHeader(F("Access-Control-Allow-Methods"), F("PUT,POST,GET,OPTIONS"));
    server.sendHeader(F("Access-Control-Allow-Headers"), F("Content-Type,Authorization"));
}

void JaamWeb::sendCrossOriginHeader(){
    LOG.printf("[WEB] sendCORSHeader\n");
    setCrossOrigin();
    server.send(204);
}

bool JaamWeb::validateMutatingRequest() {
    // Verify this is a POST request (should already be enforced by route registration)
    if (server.method() != HTTP_POST) {
        LOG.printf("[WEB] Rejected non-POST mutating request\n");
        server.send(405, "application/json", "{\"error\":\"Method not allowed\"}");
        return false;
    }
    
    // Get the Origin or Referer header
    String origin = server.header("Origin");
    String referer = server.header("Referer");
    
    // Get the Host header to determine valid same-origin
    String host = server.header("Host");
    
    LOG.printf("[WEB] Validating mutating request - Origin: '%s', Referer: '%s', Host: '%s'\n", 
        origin.c_str(), referer.c_str(), host.c_str());
    
    // If neither Origin nor Referer is present, allow (direct/local requests, API clients)
    // CSRF attacks from browsers will always include Origin/Referer
    if (origin.isEmpty() && referer.isEmpty()) {
        LOG.printf("[WEB] Allowing mutating request without Origin/Referer (direct/API request)\n");
        return true;
    }
    
    // Validate Origin matches Host (same-origin check)
    if (!origin.isEmpty()) {
        // Extract host:port from Origin (format: http://host:port or https://host:port)
        String originHost = origin;
        
        // Remove protocol
        int protocolEnd = originHost.indexOf("://");
        if (protocolEnd != -1) {
            originHost = originHost.substring(protocolEnd + 3);
        }
        
        // Remove path (everything after first /)
        int pathStart = originHost.indexOf('/');
        if (pathStart != -1) {
            originHost = originHost.substring(0, pathStart);
        }
        
        // Exact match: originHost must equal host
        if (originHost != host) {
            LOG.printf("[WEB] Rejected mutating request: Origin mismatch (expected '%s', got '%s')\n", 
                host.c_str(), originHost.c_str());
            server.send(403, "application/json", "{\"error\":\"Forbidden: origin mismatch\"}");
            return false;
        }
    }
    
    // Validate Referer contains Host (if no Origin header)
    if (origin.isEmpty() && !referer.isEmpty()) {
        // Extract host:port from Referer URL
        String refererHost = referer;
        
        // Remove protocol
        int protocolEnd = refererHost.indexOf("://");
        if (protocolEnd != -1) {
            refererHost = refererHost.substring(protocolEnd + 3);
        }
        
        // Remove path (everything after first /)
        int pathStart = refererHost.indexOf('/');
        if (pathStart != -1) {
            refererHost = refererHost.substring(0, pathStart);
        }
        
        // Exact match: refererHost must equal host
        if (refererHost != host) {
            LOG.printf("[WEB] Rejected mutating request: Referer mismatch (expected '%s', got '%s')\n", 
                host.c_str(), refererHost.c_str());
            server.send(403, "application/json", "{\"error\":\"Forbidden: referer mismatch\"}");
            return false;
        }
    }
    
    LOG.printf("[WEB] Mutating request validated successfully\n");
    return true;
}

void JaamWeb::handleNotFound() {
    LOG.printf("[WEB] Not found: %s\n", server.uri().c_str());
    server.send(404, "text/plain", "Not found");
}

// --- Auth ---

static String generateToken() {
    String token;
    token.reserve(32);
    const char chars[] = "0123456789abcdef";
    for (int i = 0; i < 32; i++) {
        token += chars[esp_random() % 16];
    }
    return token;
}

static String parseCookie(const String& cookieHeader, const String& name) {
    String prefix = name + "=";
    int start = 0;
    while (start <= (int)cookieHeader.length()) {
        int sep = cookieHeader.indexOf(';', start);
        String pair = (sep >= 0) ? cookieHeader.substring(start, sep) : cookieHeader.substring(start);
        pair.trim();
        if (pair.startsWith(prefix)) return pair.substring(prefix.length());
        if (sep < 0) break;
        start = sep + 1;
    }
    return "";
}

static bool constantTimeEquals(const String& a, const String& b) {
    if (a.length() != b.length()) return false;
    uint8_t diff = 0;
    for (size_t i = 0; i < a.length(); i++) diff |= (uint8_t)a[i] ^ (uint8_t)b[i];
    return diff == 0;
}

bool JaamWeb::requireAuth() {
    if (!settings->getBool(WEB_AUTH_ENABLED)) return true;
    if (sessionToken.length() > 0) {
        String tok = parseCookie(server.header("Cookie"), "session");
        if (constantTimeEquals(tok, sessionToken)) return true;
    }
    server.sendHeader("Location", "/login");
    server.send(302, "text/plain", "");
    return false;
}

void JaamWeb::handleLogin() {
    if (!settings->getBool(WEB_AUTH_ENABLED)) {
        server.sendHeader("Location", "/");
        server.send(302, "text/plain", "");
        return;
    }
    if (sessionToken.length() > 0) {
        String tok = parseCookie(server.header("Cookie"), "session");
        if (constantTimeEquals(tok, sessionToken)) {
            server.sendHeader("Location", "/");
            server.send(302, "text/plain", "");
            return;
        }
    }
    server.sendHeader("Content-Encoding", "gzip");
    server.sendHeader("Cache-Control", "no-cache");
    server.setContentLength(login_html_gz_len);
    server.send_P(200, "text/html", (const char*)login_html_gz, login_html_gz_len);
}

void JaamWeb::handleLoginPost() {
    if (!settings->getBool(WEB_AUTH_ENABLED)) {
        server.sendHeader("Location", "/");
        server.send(302, "text/plain", "");
        return;
    }
    String recovery = server.arg("recovery");
    if (recovery.length() > 0) {
        if (recoveryToken.length() > 0 && constantTimeEquals(recovery, recoveryToken)) {
            recoveryToken = "";
            sessionToken = generateToken();
            server.sendHeader("Set-Cookie", "session=" + sessionToken + "; HttpOnly; SameSite=Lax; Path=/");
            server.sendHeader("Location", "/");
            server.send(302, "text/plain", "");
        } else {
            server.sendHeader("Location", "/login?error=2");
            server.send(302, "text/plain", "");
        }
        return;
    }
    String storedPass = settings->getString(WEB_PASSWORD);
    if (storedPass.length() == 0) {
        server.sendHeader("Location", "/login?error=3");
        server.send(302, "text/plain", "");
        return;
    }
    String login = server.arg("login");
    String pass = server.arg("password");
    String storedLogin = settings->getString(WEB_LOGIN);
    if (constantTimeEquals(login, storedLogin) && constantTimeEquals(pass, storedPass)) {
        sessionToken = generateToken();
        server.sendHeader("Set-Cookie", "session=" + sessionToken + "; HttpOnly; SameSite=Lax; Path=/");
        server.sendHeader("Location", "/");
        server.send(302, "text/plain", "");
    } else {
        server.sendHeader("Location", "/login?error=1");
        server.send(302, "text/plain", "");
    }
}

void JaamWeb::handleLogout() {
    if (!requireAuth()) return;
    if (!validateMutatingRequest()) return;
    sessionToken = "";
    server.sendHeader("Set-Cookie", "session=; HttpOnly; SameSite=Lax; Path=/; Max-Age=0");
    server.sendHeader("Location", "/login");
    server.send(302, "text/plain", "");
}

void JaamWeb::setStrips(Adafruit_NeoPixel* strip_main, Adafruit_NeoPixel* strip_bg, Adafruit_NeoPixel* strip_service) {
    this->strip_main = strip_main;
    this->strip_bg = strip_bg;
    this->strip_service = strip_service;
}

void JaamWeb::begin(Adafruit_NeoPixel* strip_main, Adafruit_NeoPixel* strip_bg, Adafruit_NeoPixel* strip_service) {
    setStrips(strip_main, strip_bg, strip_service);

    if (settings->getBool(WEB_AUTH_ENABLED)) {
        recoveryToken = generateToken();
        LOG.printf("[WEB] Recovery token: %s\n", recoveryToken.c_str());
    }

    // Налаштування веб-сервера
    const char* headerKeys[] = {"Cookie", "Origin", "Referer", "Host", "If-None-Match"};
    server.collectHeaders(headerKeys, 5);

    //server.enableCORS();
    server.on("/login",  HTTP_GET,  [this]() { this->handleLogin(); });
    server.on("/login",  HTTP_POST, [this]() { this->handleLoginPost(); });
    server.on("/logout", HTTP_POST, [this]() { this->handleLogout(); });

    server.on("/", HTTP_GET, [this]() { if (!requireAuth()) return; this->handleUiPage(); });
    server.on("/", HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });
    server.on("/styles.css", HTTP_GET, [this]() { this->handleCss(); });
    server.on("/scripts.js", HTTP_GET, [this]() { this->handleJs(); });
    server.on("/map-editor.css", HTTP_GET, [this]() { this->handleMapEditorCss(); });
    server.on("/map-editor.js", HTTP_GET, [this]() { this->handleMapEditorJs(); });
    server.on("/bg-color-editor.css", HTTP_GET, [this]() { this->handleBgColorEditorCss(); });
    server.on("/bg-color-editor.js", HTTP_GET, [this]() { this->handleBgColorEditorJs(); });
    server.on("/map-editor", HTTP_GET, [this]() { if (!requireAuth()) return; this->handleMapEditor(); });
    server.on("/save-map", HTTP_POST, [this]() { if (!requireAuth()) return; this->handleSaveMap(); });
    server.on("/bg-color-editor", HTTP_GET, [this]() { if (!requireAuth()) return; this->handleBgColorEditor(); });
    server.on("/bg-colors-data", HTTP_GET, [this]() { if (!requireAuth()) return; this->handleBgColorsData(); });
    server.on("/bg-colors-data", HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });
    server.on("/save-bg-colors", HTTP_POST, [this]() { if (!requireAuth()) return; this->handleSaveBgColors(); });
    server.on("/parameter", HTTP_POST, [this]() { if (!requireAuth()) return; this->handleParameter(); });
    server.on("/parameter", HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });
    server.on("/color", HTTP_POST, [this]() { if (!requireAuth()) return; this->handleColorParameter(); });
    server.on("/color", HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });
    server.on("/text", HTTP_POST, [this]() { if (!requireAuth()) return; this->handleTextParameter(); });
    server.on("/text", HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });
    server.on("/system-info", HTTP_GET, [this]() { if (!requireAuth()) return; this->handleSystemInfo(); });
    server.on("/system-info", HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });
    server.on("/alerts-info", HTTP_GET, [this]() { if (!requireAuth()) return; this->handleAlertsInfo(); });
    server.on("/alerts-info", HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });
    server.on("/logs-info", HTTP_GET, [this]() { if (!requireAuth()) return; this->handleLogsInfo(); });
    server.on("/logs-info", HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });
    server.on("/logs-clear", HTTP_POST, [this]() { if (!requireAuth()) return; this->handleLogsClear(); });
    server.on("/logs-clear", HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });
    server.on("/ui-schema/models", HTTP_GET, [this]() { if (!requireAuth()) return; this->handleUiSchemaModels(); });
    server.on("/ui-schema/models", HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });
    server.on("/ui-schema/sections", HTTP_GET, [this]() { if (!requireAuth()) return; this->handleUiSchemaSections(); });
    server.on("/ui-schema/sections", HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });
    server.on("/ui-schema/dropdown_lists", HTTP_GET, [this]() { if (!requireAuth()) return; this->handleUiSchemaDropdownLists(); });
    server.on("/ui-schema/dropdown_lists", HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });
    server.on("/ui-schema/controls", HTTP_GET, [this]() { if (!requireAuth()) return; this->handleUiSchemaControls(); });
    server.on("/ui-schema/controls", HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });
    server.on("/ui-schema/controls/values", HTTP_GET, [this]() { if (!requireAuth()) return; this->handleUiSchemaControlsValues(); });
    server.on("/ui-schema/controls/values", HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });
    server.on("/map-data", HTTP_GET, [this]() { if (!requireAuth()) return; this->handleMapData(); });
    server.on("/map-data", HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });

    server.on("/settings/backup", HTTP_GET, [this]() { if (!requireAuth()) return; this->handleSettingsBackup(); });
    server.on("/settings/backup", HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });
    server.on("/settings/restore", HTTP_POST, [this]() { if (!requireAuth()) return; this->handleSettingsRestore(); });
    server.on("/settings/restore", HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });
    server.on("/settings/reset", HTTP_POST, [this]() { if (!requireAuth()) return; this->handleSettingsReset(); });
    server.on("/settings/reset", HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });

    server.on("/wifi",              HTTP_GET,     [this]() { if (!requireAuth()) return; this->handleWifiPage(); });
    server.on("/api/wifi/networks", HTTP_GET,     [this]() { if (!requireAuth()) return; this->handleWifiNetworks(); });
    server.on("/api/wifi/networks", HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });
    server.on("/api/wifi/add",      HTTP_POST,    [this]() { if (!requireAuth()) return; this->handleWifiAdd(); });
    server.on("/api/wifi/add",      HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });
    server.on("/api/wifi/remove",   HTTP_POST,    [this]() { if (!requireAuth()) return; this->handleWifiRemove(); });
    server.on("/api/wifi/remove",   HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });
    server.on("/api/wifi/scan",     HTTP_POST,    [this]() { if (!requireAuth()) return; this->handleWifiScan(); });
    server.on("/api/wifi/scan",     HTTP_GET,     [this]() { if (!requireAuth()) return; this->handleWifiScanResults(); });
    server.on("/api/wifi/scan",     HTTP_OPTIONS, [this]() { this->sendCrossOriginHeader(); });

    server.on("/favicon.png", HTTP_GET, [this]() { server.send(204); });
    server.onNotFound([this]() { this->handleNotFound(); });

    server.begin();
}

void JaamWeb::handleClient() {
    if (!wifi || !wifi->isConnected()) {
        return;
    }
    server.handleClient();
}

void JaamWeb::handleSystemInfo() {
    setCrossOrigin();
    String response = getSystemInfoJson();
    sendCompressedJson(&server, response);
    response.clear();
}

void JaamWeb::handleAlertsInfo() {
    setCrossOrigin();
    String response = getAlertsJson();
    sendCompressedJson(&server, response);
    response.clear();
}

void JaamWeb::handleLogsInfo() {
    setCrossOrigin();
    
    // Get limit from query parameter (defaults to the whole buffer)
    int limit = JaamLogsManager::MAX_LOGS;
    if (server.hasArg("limit")) {
        String limitStr = server.arg("limit");
        int parsed = 0;
        if (parseStrictInt(limitStr, parsed)) {
            limit = constrain(parsed, 10, JaamLogsManager::MAX_LOGS);
        }
    }
    
    String response = logsManager.getLogsJson(limit);
    sendCompressedJson(&server, response);
    response.clear();
}

void JaamWeb::handleLogsClear() {
    if (!validateMutatingRequest()) return;
    setCrossOrigin();

    // Log before clearing: LOG is captured into the very buffer being cleared, so
    // logging afterwards would leave the confirmation as its only entry
    LOG.printf("[WEB] Clearing logs buffer\n");
    logsManager.clearLogs();
    server.send(200, "application/json", "{\"success\":true}");
}

void JaamWeb::handleMapData() {
    setCrossOrigin();
    
    JsonDocument doc;
    JsonArray regions = doc["regions"].to<JsonArray>();
    
    // Use already loaded currentMap
    for (int i = 0; i < MAX_REGIONS; ++i) {
        if ((DISTRICTS[i].id == 0 && i > 0)) {
            continue;
        }
        
        JsonObject region = regions.add<JsonObject>();
        region["id"] = DISTRICTS[i].id;
        region["name"] = DISTRICTS[i].name;
        region["sub"] = DISTRICTS[i].sub;
        
        // Find LED positions for this region in currentMap
        const RegionLedMapMeta* meta = findRegionMeta(DISTRICTS[i].id);
        if (meta && meta->led_count > 0) {
            const uint16_t* leds = getRegionLeds(meta);
            if (!leds) {
                region["leds_string"] = "";
                continue;
            }
            JsonArray ledsArray = region["leds"].to<JsonArray>();
            String leds_str = "";
            
            for (uint8_t k = 0; k < meta->led_count; ++k) {
                ledsArray.add(leds[k]);
                if (k > 0) leds_str += ", ";
                leds_str += String(leds[k]);
            }
            region["leds_string"] = leds_str;
        } else {
            region["leds_string"] = "";
        }
    }

    // Серіалізуємо JSON у компактному форматі
    String response;
    serializeJson(doc, response);
    sendCompressedJson(&server, response);
    response.clear();
}

void JaamWeb::handleUiPage() {
        // Prevent HTML caching to ensure new CSS/JS versions are loaded
        server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
        server.sendHeader("Pragma", "no-cache");
        server.sendHeader("Expires", "0");
        
        // Serve a dynamic UI page that mirrors getHtmlTemplate design but renders from /ui-schema
        String html;
        html.reserve(12000);

        // Head start
        html += R"HTML(
<!DOCTYPE html>
<html>
<head>
<title>)HTML";
        String deviceName = settings->getString(DEVICE_NAME);
        if (deviceName.isEmpty()) deviceName = "JAAM";
        html += deviceName;
        html += R"HTML(</title>
)HTML";
        // Inject meta and link to external CSS/JS with version hashes
        html += getMeta();
        html += "<link rel=\"stylesheet\" href=\"/styles.css?v=" + String(styles_css_hash) + "\">\n";
        html += "<script>window.JAAM_HASHES={uiModels:'" + String(ui_schema_models_json_hash) + "',uiSections:'" + String(ui_schema_sections_json_hash) + "',uiControls:'" + String(ui_schema_controls_json_hash) + "'};</script>\n";
        html += "<script src=\"/scripts.js?v=" + String(scripts_js_hash) + "\"></script>\n";

        // Body start
        html += R"HTML(
</head>
<body>
    <div class='container'>
        <div class='header-container'>
            <h1>)HTML";
        String deviceDesc = settings->getString(DEVICE_DESCRIPTION);
        if (deviceDesc.isEmpty()) deviceDesc = "JAAM LED Control";
        html += deviceDesc;
        html += R"HTML(</h1>
            <div class='header-buttons'>
                <button class='control-button' id='systemPanelToggle' onclick='toggleSystemPanel()' title='Показати/сховати системну панель'>
                    <svg viewBox='0 0 24 24'>
                        <path fill='currentColor' fill-rule='evenodd' clip-rule='evenodd' d='M13,9V7H11V9H13M13,17V11H11V17H13M12,2A10,10 0 0,0 2,12A10,10 0 0,0 12,22A10,10 0 0,0 22,12A10,10 0 0,0 12,2Z'/>
                    </svg>
                </button>
                <button class='control-button' id='alertsPanelToggle' onclick='toggleAlertsPanel()' title='Показати/сховати панель тривог'>
                    <svg viewBox='0 0 24 24'>
                        <path fill='currentColor' fill-rule='evenodd' clip-rule='evenodd' d='M13,14H11V10H13M13,18H11V16H13M1,21H23L12,2L1,21Z'/>
                    </svg>
                </button>
                <button class='control-button' id='logsPanelToggle' onclick='toggleLogsPanel()' title='Показати/сховати логи'>
                    <svg viewBox='0 0 24 24'>
                        <path fill='currentColor' fill-rule='evenodd' clip-rule='evenodd' d='M6,2A2,2 0 0,0 4,4V20A2,2 0 0,0 6,22H18A2,2 0 0,0 20,20V8L14,2H6Z M14,2V8H20L14,2Z M7,11H17V12.5H7V11Z M7,14H17V15.5H7V14Z M7,17H15V18.5H7V17Z'/>
                    </svg>
                </button>
                <button class='control-button theme-toggle' onclick='toggleTheme()' title='Перемкнути тему'>
                    <svg viewBox='0 0 24 24'>
                        <path fill='currentColor' fill-rule='evenodd' clip-rule='evenodd' d='M12,18C11.11,18 10.26,17.8 9.5,17.46C11.56,16.06 13,13.72 13,11A6.8,6.8 0 0,0 9.5,4.54C10.26,4.2 11.11,4 12,4A8,8 0 0,1 20,12A8,8 0 0,1 12,20M12,2A10,10 0 0,0 2,12A10,10 0 0,0 12,22A10,10 0 0,0 22,12A10,10 0 0,0 12,2Z'/>
                    </svg>
                </button>)HTML";
        if (settings->getBool(WEB_AUTH_ENABLED)) {
            html += R"HTML(
                <form method='POST' action='/logout' style='display:inline'>
                    <button type='submit' class='control-button' title='Вийти'>
                        <svg viewBox='0 0 24 24'>
                            <path fill='currentColor' d='M17,17.25V14H10V10H17V6.75L22.25,12L17,17.25M13,2A2,2 0 0,1 15,4V8H13V4H4V20H13V16H15V20A2,2 0 0,1 13,22H4A2,2 0 0,1 2,20V4A2,2 0 0,1 4,2H13Z'/>
                        </svg>
                    </button>
                </form>)HTML";
        }
        html += R"HTML(
            </div>
        </div>

        <!-- System panel (rendered dynamically from /system-info schema) -->
        <div class='system-panel' id='systemPanel'>
            <span class='system-loading'>Завантаження...</span>
        </div>

        <!-- Alerts panel (content filled by updateAlertsInfo) -->
        <div class='alerts-panel' id='alertsPanel'>
            <div class='alert-metric'>
                <svg class='metric-icon' viewBox='0 0 24 24'>
                    <path d='M13,14H11V10H13M13,18H11V16H13M1,21H23L12,2L1,21Z'/>
                </svg>
                <span class='metric-label'>Активні тривоги:</span>
                <span class='metric-value' id='alertsContent'>
                    <span class='alerts-loading'>Завантаження...</span>
                </span>
            </div>
            <div id='alertsDetailsPanel'></div>
        </div>

        <!-- Logs panel (content filled by updateLogsInfo) -->
        <div class='logs-panel' id='logsPanel'>
            <div class='logs-header'>
                <h3>Логи пристрою</h3>
                <div class='logs-buttons'>
                    <button class='logs-control-btn' id='logsToggleBtn' onclick='toggleLogStream()'>Показати</button>
                    <button class='logs-control-btn' onclick='downloadLogs()' title='Зберегти логи у файл' aria-label='Зберегти логи у файл'>⤓</button>
                    <button class='logs-control-btn logs-clear-btn' onclick='clearLogs()' title='Очистити логи' aria-label='Очистити логи'>✕</button>
                </div>
            </div>
            <div class='logs-content' id='logsContent'>
                <div class='logs-empty'>Натисніть "Показати" для отримання логів</div>
            </div>
        </div>

        <!-- Navigation and controls -->
        <div id='uiControls'></div>
    </div>
</body>
</html>
)HTML";
    sendCompressedHtml(&server, html);
    html.clear(); // Звільнення пам'яті
    // Перевіряємо, чи клієнт ще підключений перед flush
    WiFiClient client = server.client();
    if (client && client.connected()) {
        client.flush();
    }
}

// Helper to push dropdown options to a JsonArray as compact lists: [id, name, sub, disabled]
static void appendOptionsList(JsonArray arr, const SettingListItem items[], int itemCount) {
    for (int i = 0; i < itemCount; ++i) {
        // Skip items with ignore=true unless they have showDisabled=true
        if (items[i].ignore && !items[i].showDisabled) continue;
        
        JsonArray opt = arr.add<JsonArray>();
        opt.add(items[i].id);
        opt.add(items[i].name);
        opt.add(items[i].sub ? 1 : 0);
        opt.add(items[i].showDisabled ? 1 : 0);  // disabled
    }
}

void JaamWeb::handleSaveMap() {
    if (!validateMutatingRequest()) return;
    if (storage == nullptr) {
        LOG.printf("[WEB] Storage is not set\n");
        server.send(500, "text/plain", "Storage not initialized");
        return;
    }

    // Спочатку збираємо дані у тимчасові структури
    struct TempRegion {
        uint16_t region_id;
        std::vector<uint16_t> leds;
    };
    std::vector<TempRegion> tempRegions;

    // Парсимо параметри з форми
    for (int i = 0; i < server.args(); ++i) {
        String argName = server.argName(i);
        if (argName.startsWith("region_")) {
            int parsedRegionId = 0;
            if (!parseStrictInt(argName.substring(7), parsedRegionId) ||
                parsedRegionId < 0 || parsedRegionId > 65535) {
                server.send(400, "text/plain", "Invalid region id");
                return;
            }
            uint16_t region_id = static_cast<uint16_t>(parsedRegionId);
            String value = server.arg(i);
            value.trim();

            if (value.length() > 0) {
                TempRegion tempRegion;
                tempRegion.region_id = region_id;
                
                // Парсимо LED позиції (comma-separated)
                int lastComma = -1;
                for (int k = 0; k < value.length(); ++k) {
                    if (value.charAt(k) == ',') {
                        String num_str = value.substring(lastComma + 1, k);
                        num_str.trim();
                        if (num_str.length() > 0) {
                            int parsedLed = 0;
                            if (!parseStrictInt(num_str, parsedLed) ||
                                parsedLed < 0 || parsedLed >= MAX_LEDS_STRIP_MAIN) {
                                server.send(400, "text/plain", "Invalid LED index");
                                return;
                            }
                            if (tempRegion.leds.size() >= MAX_LEDS_PER_REGION) {
                                server.send(400, "text/plain", "Too many LEDs in region");
                                return;
                            }
                            tempRegion.leds.push_back(static_cast<uint16_t>(parsedLed));
                        }
                        lastComma = k;
                    }
                }
                // Останнє число після останньої коми
                String num_str = value.substring(lastComma + 1);
                num_str.trim();
                if (num_str.length() > 0) {
                    int parsedLed = 0;
                    if (!parseStrictInt(num_str, parsedLed) ||
                        parsedLed < 0 || parsedLed >= MAX_LEDS_STRIP_MAIN) {
                        server.send(400, "text/plain", "Invalid LED index");
                        return;
                    }
                    if (tempRegion.leds.size() >= MAX_LEDS_PER_REGION) {
                        server.send(400, "text/plain", "Too many LEDs in region");
                        return;
                    }
                    tempRegion.leds.push_back(static_cast<uint16_t>(parsedLed));
                }
                
                if (tempRegion.leds.size() > 0) {
                    tempRegions.push_back(tempRegion);
                }
            }
        }
    }

    if (tempRegions.empty()) {
        LOG.printf("[WEB] No regions to save\n");
        server.send(400, "text/plain", "No regions to save");
        return;
    }

    // Підраховуємо загальну кількість LED
    size_t totalLeds = 0;
    for (const auto& region : tempRegions) {
        totalLeds += region.leds.size();
    }

    LOG.printf("[WEB] Saving custom map: %zu regions, %zu LEDs\n", tempRegions.size(), totalLeds);

    // Створюємо flat array структури
    RegionLedMapMeta* meta = new (std::nothrow) RegionLedMapMeta[tempRegions.size()];
    uint16_t* leds = new (std::nothrow) uint16_t[totalLeds];

    if (!meta || !leds) {
        LOG.printf("[WEB] Failed to allocate memory for custom map\n");
        if (meta) delete[] meta;
        if (leds) delete[] leds;
        server.send(500, "text/plain", "Memory allocation failed");
        return;
    }

    // Заповнюємо дані
    size_t currentLedIndex = 0;
    for (size_t i = 0; i < tempRegions.size(); ++i) {
        meta[i].region_id = tempRegions[i].region_id;
        meta[i].start_index = currentLedIndex;
        meta[i].led_count = tempRegions[i].leds.size();

        for (size_t j = 0; j < tempRegions[i].leds.size(); ++j) {
            leds[currentLedIndex++] = tempRegions[i].leds[j];
        }
    }

    // Зберігаємо
    bool success = storage->saveCurrentMap(meta, leds, tempRegions.size());
    
    delete[] meta;
    delete[] leds;

    if (success) {
        LOG.printf("[WEB] Custom map saved successfully.\n");
        server.sendHeader("Location", "/map-editor", true);
        requestRecalculateLeds();
        requestAdaptColors();
        handleReconnectWebsocket(true); // дія користувача: без очікування backoff
        server.send(303);
    } else {
        LOG.printf("[WEB] Custom map saving error.\n");
        server.send(500, "text/plain", "Failed to save custom map");
    }
}

void JaamWeb::handleMapEditor() {
    // Prevent HTML caching to ensure new CSS/JS versions are loaded
    server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    server.sendHeader("Pragma", "no-cache");
    server.sendHeader("Expires", "0");
    
    String html = "<!DOCTYPE html><html>";
    html += "<head>";
    String deviceName = settings->getString(DEVICE_NAME);
    if (deviceName.isEmpty()) deviceName = "JAAM";
    html += "<title>" + deviceName + "</title>";
    html += getMeta();
    html += "<link rel=\"stylesheet\" href=\"/styles.css?v=" + String(styles_css_hash) + "\">";
    html += "<script src=\"/scripts.js?v=" + String(scripts_js_hash) + "\"></script>";
    html += "<link rel=\"stylesheet\" href=\"/map-editor.css?v=" + String(map_editor_css_hash) + "\">";
    html += "<script src=\"/map-editor.js?v=" + String(map_editor_js_hash) + "\"></script>";
    
    html += "</head><body>";

    html += "<div class='container'>";
    html += "<div class='header-container'>";
    html += "<h1>Редактор власної карти LED</h1>";
    html += "<div class='header-buttons'>";
    html += "<button id='saveBtn' onclick='saveMap()' disabled class='control-button' title='Зберегти карту'>Завантаження...</button>";
    html += "<button id='exportBtn' onclick='exportMap()' class='control-button' title='Експортувати карту в JSON' style='display: none;'>Експорт</button>";
    html += "<button id='importBtn' onclick='document.getElementById(\"importFileInput\").click()' class='control-button' title='Імпортувати карту з JSON' style='display: none;'>Імпорт</button>";
    html += "<input type='file' id='importFileInput' accept='.json' style='display: none;' onchange='importMapFromFile(event)'>";
    html += "<button class='control-button theme-toggle' onclick='toggleTheme()' title='Перемкнути тему'>";
    html += "<svg viewBox='0 0 24 24'>";
    html += "<path d='M12,18C11.11,18 10.26,17.8 9.5,17.46C11.56,16.06 13,13.72 13,11A6.8,6.8 0 0,0 9.5,4.54C10.26,4.2 11.11,4 12,4A8,8 0 0,1 20,12A8,8 0 0,1 12,20M12,2A10,10 0 0,0 2,12A10,10 0 0,0 12,22A10,10 0 0,0 22,12A10,10 0 0,0 12,2Z'/>";
    html += "</svg>";
    html += "</button>";
    html += "</div>";
    html += "</div>";
    html += "</div>";
    
    // Container for dynamically loaded map content
    html += "<div id='mapContent'>";
    html += "<div style='text-align: center; padding: 20px; color: var(--secondary-text);'>Завантаження даних карти...</div>";
    html += "</div>";
    
    html += "</div></body></html>";
    sendCompressedHtml(&server, html);
    html.clear(); // Звільнення пам'яті
    WiFiClient client = server.client();
    if (client && client.connected()) {
        client.flush();
    }
}

void JaamWeb::handleBgColorsData() {
    setCrossOrigin();
    
    JsonDocument doc;
    JsonObject data = doc.to<JsonObject>();
    
    int bgLedCount = hardware.getBgLedsCount();
    data["count"] = bgLedCount;
    
    JsonArray colors = data["colors"].to<JsonArray>();
    
    if (bgLedCount > 0) {
        // Використовуємо глобальну структуру bgLedColors
        for (int i = 0; i < bgLedCount; ++i) {
            JsonObject color = colors.add<JsonObject>();
            color["led"] = i;
            
            uint32_t ledColor = getBgLedColor(i);
            String colorHex = String(ledColor, HEX);
            while (colorHex.length() < 6) colorHex = "0" + colorHex;
            color["color"] = colorHex;
        }
    }
    
    // Серіалізуємо JSON у компактному форматі
    String response;
    serializeJson(doc, response);
    sendCompressedJson(&server, response);
    response.clear();
}

void JaamWeb::handleSaveBgColors() {
    if (!validateMutatingRequest()) return;
    LOG.printf("[WEB] Handling save BG colors request\n");
    if (storage == nullptr) {
        LOG.printf("[WEB] Storage is not set\n");
        server.send(500, "text/plain", "Storage not initialized");
        return;
    }
    
    int bgLedCount = hardware.getBgLedsCount();
    if (bgLedCount <= 0) {
        server.send(400, "text/plain", "BG LED count not configured");
        return;
    }
    
    uint32_t* colors = new uint32_t[bgLedCount];
    
    // Ініціалізуємо чорним кольором
    for (int i = 0; i < bgLedCount; ++i) {
        colors[i] = 0x000000;
    }
    
    // Парсимо кольори з POST даних
    for (int i = 0; i < bgLedCount; ++i) {
        String paramName = "color_" + String(i);
        if (server.hasArg(paramName)) {
            String colorStr = server.arg(paramName);
            // Видаляємо символ '#' якщо є
            if (colorStr.startsWith("#")) {
                colorStr = String(colorStr.c_str() + 1); // Skip first character
            }
            colors[i] = strtol(colorStr.c_str(), nullptr, 16);
            LOG.printf("[WEB] Setting LED %d color: %s -> 0x%06X\n", i, colorStr.c_str(), colors[i]);
        }
    }
    
    if (storage->saveBgLedColors(colors, bgLedCount)) {
        LOG.printf("[WEB] BG LED colors saved successfully and global structure updated.\n");
        requestToRegenerateBgColorMap();
        requestAdaptColors();
        server.sendHeader("Location", "/bg-color-editor", true);
        server.send(303);
    } else {
        LOG.printf("[WEB] BG LED colors saving error.\n");
        server.send(500, "text/plain", "BG LED colors save error");
    }
    
    delete[] colors;
}

void JaamWeb::handleBgColorEditor() {
    // Prevent HTML caching to ensure new CSS/JS versions are loaded
    server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    server.sendHeader("Pragma", "no-cache");
    server.sendHeader("Expires", "0");
    
    String html = "<!DOCTYPE html><html>";
    html += "<head>";
    String deviceName = settings->getString(DEVICE_NAME);
    if (deviceName.isEmpty()) deviceName = "JAAM";
    html += "<title>" + deviceName + "</title>";
    html += getMeta();
    html += "<link rel=\"stylesheet\" href=\"/styles.css?v=" + String(styles_css_hash) + "\">";
    html += "<script src=\"/scripts.js?v=" + String(scripts_js_hash) + "\"></script>";
    html += "<link rel=\"stylesheet\" href=\"/bg-color-editor.css?v=" + String(bg_color_editor_css_hash) + "\">";
    html += "<script src=\"/bg-color-editor.js?v=" + String(bg_color_editor_js_hash) + "\"></script>";
    
    html += "</head><body>";

    html += "<div class='container'>";
    html += "<div class='header-container'>";
    html += "<h1>Редактор кольорів задніх LED</h1>";
    html += "<div class='header-buttons'>";
    html += "<button id='saveBtn' onclick='saveColors()' disabled class='control-button' title='Зберегти кольори'>Завантаження...</button>";
    html += "<button class='control-button theme-toggle' onclick='toggleTheme()' title='Перемкнути тему'>";
    html += "<svg viewBox='0 0 24 24'>";
    html += "<path d='M12,18C11.11,18 10.26,17.8 9.5,17.46C11.56,16.06 13,13.72 13,11A6.8,6.8 0 0,0 9.5,4.54C10.26,4.2 11.11,4 12,4A8,8 0 0,1 20,12A8,8 0 0,1 12,20M12,2A10,10 0 0,0 2,12A10,10 0 0,0 12,22A10,10 0 0,0 22,12A10,10 0 0,0 12,2Z'/>";
    html += "</svg>";
    html += "</button>";
    html += "</div>";
    html += "</div>";
    html += "</div>";
    
    // Container for dynamically loaded color content
    html += "<div id='colorContent'>";
    html += "</div></body></html>";
    sendCompressedHtml(&server, html);
    html.clear(); // Звільнення пам'яті
    WiFiClient client = server.client();
    if (client && client.connected()) {
        client.flush();
    }
}

void JaamWeb::buildUiSchemaDropdownLists(JsonDocument& doc) {
    JsonObject dropdownLists = doc["dropdown_lists"].to<JsonObject>();
    {
        JsonArray arr = dropdownLists["hardware"].to<JsonArray>();
        appendOptionsList(arr, HARDWARE_OPTIONS, HARDWARE_OPTIONS_COUNT);
    }
    {
        JsonArray arr = dropdownLists["display_model"].to<JsonArray>();
        appendOptionsList(arr, DISPLAY_TYPES, DISPLAY_TYPES_COUNT);
    }
    {
        JsonArray arr = dropdownLists["display_height"].to<JsonArray>();
        appendOptionsList(arr, DISPLAY_HEIGHTS, DISPLAY_HEIGHT_COUNT);
    }
    {
        JsonArray arr = dropdownLists["display_rotation"].to<JsonArray>();
        appendOptionsList(arr, DISPLAY_ROTATIONS, DISPLAY_ROTATION_COUNT);
    }
    {
        JsonArray arr = dropdownLists["clock_font"].to<JsonArray>();
        appendOptionsList(arr, CLOCK_FONTS, CLOCK_FONTS_COUNT);
    }
    {
        JsonArray arr = dropdownLists["display_mode"].to<JsonArray>();
        appendOptionsList(arr, DISPLAY_MODES, DISPLAY_MODES_COUNT);
    }
    {
        JsonArray arr = dropdownLists["districts"].to<JsonArray>();
        appendOptionsList(arr, DISTRICTS, MAX_REGIONS);
    }
    {
        JsonArray arr = dropdownLists["bg_led_mode"].to<JsonArray>();
        appendOptionsList(arr, BG_LED_MODES, BG_LED_MODES_COUNT);
    }
    {
        JsonArray arr = dropdownLists["map_mode"].to<JsonArray>();
        appendOptionsList(arr, MAP_MODES, MAP_MODES_COUNT);
    }
    {
        JsonArray arr = dropdownLists["led_color_formats"].to<JsonArray>();
        appendOptionsList(arr, LED_COLOR_FORMATS, LED_COLOR_FORMATS_COUNT);
    }
    {
        JsonArray arr = dropdownLists["led_frequencies"].to<JsonArray>();
        appendOptionsList(arr, LED_FREQUENCIES, LED_FREQUENCIES_COUNT);
    }
    {
        JsonArray arr = dropdownLists["animation_types"].to<JsonArray>();
        appendOptionsList(arr, ANIMATION_TYPES, ANIMATION_TYPES_COUNT);
    }
    {
        JsonArray arr = dropdownLists["auto_brightness_modes"].to<JsonArray>();
        appendOptionsList(arr, AUTO_BRIGHTNESS_MODES, AUTO_BRIGHTNESS_OPTIONS_COUNT);
    }
    {
        // PRO/Mini вибирані лише коли задані обидва піни (RX і TX) — це керується живо на клієнті
        // через updateSoundSourceOptions() (scripts.js), тож тут статичний список без розрахунку
        JsonArray arr = dropdownLists["sound_sources"].to<JsonArray>();
        appendOptionsList(arr, SOUND_SOURCES, SOUND_SOURCES_COUNT);
    }
    {
        JsonArray arr = dropdownLists["melodies"].to<JsonArray>();
        appendOptionsList(arr, MELODY_NAMES, MELODIES_COUNT);
    }
    {
        // Треки не мають назв - лише порядковий номер файла на носії DFPlayer (1..dfTotalFiles).
        // Дефолтне значення - 1, а не 0, бо DFPlayer не підтримує 0 як номер треку. 
        // Тому в опціі, яка не вибрана - по замовчюванню буде гратися перший трек (1). 
        // Якщо на носії немає файлів - список буде порожнім.
        JsonArray arr = dropdownLists["tracks"].to<JsonArray>();
        // Збережений номер поза діапазоном (картку замінили, реініт ще не завершився) показуємо з позначкою,
        // щоб UI не підміняв його мовчки на «Трек 1»
        static const Type trackTypes[] = {
            TRACK_ON_ALERT, TRACK_ON_ALERT_END, TRACK_ON_EXPLOSION, TRACK_ON_CRITICAL_MIG,
            TRACK_ON_CRITICAL_STRATEGIC, TRACK_ON_CRITICAL_MIG_MISSILES, TRACK_ON_CRITICAL_STRATEGIC_MISSILES,
            TRACK_ON_CRITICAL_BALLISTIC_MISSILES, TRACK_ON_DRONES, TRACK_ON_MISSILES, TRACK_ON_KABS,
            TRACK_ON_BALLISTIC, TRACK_ON_RECON_DRONES, TRACK_ON_ALERT_LOW,
            TRACK_CLOCK_BEEP, TRACK_CLOCK_TICK, TRACK_UA_ANTHEM};
        int listMax = sound.dfTotalFiles;
        for (auto t : trackTypes) listMax = max(listMax, settings->getInt(t));
        listMax = min(listMax, DF_MAX_TRUSTED_FILES_COUNT); // значення з NVS поза межею не мають роздувати список
        for (int i = 1; i <= listMax; i++) {
            JsonArray opt = arr.add<JsonArray>();
            opt.add(i);
            opt.add(i <= sound.dfTotalFiles ? "Трек " + String(i) : "Трек " + String(i) + " (немає на носії)");
            opt.add(0);
            opt.add(0);
        }
    }
    {
        JsonArray arr = dropdownLists["button_modes_single_click"].to<JsonArray>();
        appendOptionsList(arr, SINGLE_CLICKS, SINGLE_CLICKS_COUNT);
    }
    {
        JsonArray arr = dropdownLists["button_modes_long_click"].to<JsonArray>();
        appendOptionsList(arr, LONG_CLICKS, LONG_CLICKS_COUNT);
    }
    {
        JsonArray arr = dropdownLists["alert_clear_pin_modes"].to<JsonArray>();
        appendOptionsList(arr, ALERT_CLEAR_PIN_MODES, ALERT_CLEAR_PIN_MODES_COUNT);
    }
    {
        JsonArray arr = dropdownLists["pin_levels"].to<JsonArray>();
        appendOptionsList(arr, PIN_LEVELS, PIN_LEVELS_COUNT);
    }
    {
        JsonArray arr = dropdownLists["timezones"].to<JsonArray>();
        appendOptionsList(arr, TIMEZONES, TIMEZONES_COUNT);
    }
    {
        JsonArray arr = dropdownLists["firmware_versions_beta"].to<JsonArray>();
        const JaamFirmware* firmwares = fwUpdate.getFirmwaresBeta();
        for (int i = 0; i < 10; ++i) {
            if ((firmwares[i].major | firmwares[i].minor | firmwares[i].patch | firmwares[i].beta) == 0) continue;

            char buffer[32];
            if (firmwares[i].patch > 0) {
                if (firmwares[i].beta > 0) {
                     snprintf(buffer, sizeof(buffer), "%d.%d.%d-b%d", firmwares[i].major, firmwares[i].minor, firmwares[i].patch, firmwares[i].beta);
                } else {
                     snprintf(buffer, sizeof(buffer), "%d.%d.%d", firmwares[i].major, firmwares[i].minor, firmwares[i].patch);
                }
            } else {
                if (firmwares[i].beta > 0) {
                     snprintf(buffer, sizeof(buffer), "%d.%d-b%d", firmwares[i].major, firmwares[i].minor, firmwares[i].beta);
                } else {
                     snprintf(buffer, sizeof(buffer), "%d.%d", firmwares[i].major, firmwares[i].minor);
                }
            }

            JsonArray option = arr.add<JsonArray>();
            option.add(buffer); // ID (version string)
            option.add(buffer); // Display Name
            option.add(0);      // Sub (not used)
        }
    }
    {
        JsonArray arr = dropdownLists["firmware_versions_prod"].to<JsonArray>();
        const JaamFirmware* firmwares = fwUpdate.getFirmwaresProd();
        for (int i = 0; i < 10; ++i) {
            if ((firmwares[i].major | firmwares[i].minor | firmwares[i].patch | firmwares[i].beta) == 0) continue;

            char buffer[32];
            if (firmwares[i].patch > 0) {
                if (firmwares[i].beta > 0) {
                     snprintf(buffer, sizeof(buffer), "%d.%d.%d-b%d", firmwares[i].major, firmwares[i].minor, firmwares[i].patch, firmwares[i].beta);
                } else {
                     snprintf(buffer, sizeof(buffer), "%d.%d.%d", firmwares[i].major, firmwares[i].minor, firmwares[i].patch);
                }
            } else {
                if (firmwares[i].beta > 0) {
                     snprintf(buffer, sizeof(buffer), "%d.%d-b%d", firmwares[i].major, firmwares[i].minor, firmwares[i].beta);
                } else {
                     snprintf(buffer, sizeof(buffer), "%d.%d", firmwares[i].major, firmwares[i].minor);
                }
            }

            JsonArray option = arr.add<JsonArray>();
            option.add(buffer); // ID (version string)
            option.add(buffer); // Display Name
            option.add(0);      // Sub (not used)
        }
    }
    {
        JsonArray arr = dropdownLists["fw_update_channel_options"].to<JsonArray>();
        JsonArray opt0 = arr.add<JsonArray>(); opt0.add(0); opt0.add("Prod"); opt0.add(0);
        JsonArray opt1 = arr.add<JsonArray>(); opt1.add(1); opt1.add("Beta"); opt1.add(0);
    }
}

void JaamWeb::handleUiSchemaModels() {
    setCrossOrigin();
    
    // Cache for 24 hours with hash-based ETag
    String etag = "\"" + String(ui_schema_models_json_hash) + "\"";
    server.sendHeader("Cache-Control", "public, max-age=86400");
    server.sendHeader("ETag", etag);
    
    // Check If-None-Match for 304 response
    if (server.hasHeader("If-None-Match") && server.header("If-None-Match") == etag) {
        server.send(304);
        return;
    }
    
    WiFiClient client = server.client();
    if (!client || !client.connected()) {
        return;
    }
    
    server.sendHeader("Content-Encoding", "gzip");
    server.setContentLength(ui_schema_models_json_gz_len);
    server.send_P(200, "application/json", (const char*)ui_schema_models_json_gz, ui_schema_models_json_gz_len);
}

void JaamWeb::handleUiSchemaSections() {
    setCrossOrigin();
    
    // Cache for 24 hours with hash-based ETag
    String etag = "\"" + String(ui_schema_sections_json_hash) + "\"";
    server.sendHeader("Cache-Control", "public, max-age=86400");
    server.sendHeader("ETag", etag);
    
    // Check If-None-Match for 304 response
    if (server.hasHeader("If-None-Match") && server.header("If-None-Match") == etag) {
        server.send(304);
        return;
    }
    
    WiFiClient client = server.client();
    if (!client || !client.connected()) {
        return;
    }
    
    server.sendHeader("Content-Encoding", "gzip");
    server.setContentLength(ui_schema_sections_json_gz_len);
    server.send_P(200, "application/json", (const char*)ui_schema_sections_json_gz, ui_schema_sections_json_gz_len);
}

void JaamWeb::handleUiSchemaDropdownLists() {
    setCrossOrigin();
    JsonDocument doc;
    buildUiSchemaDropdownLists(doc);
    String response;
    serializeJson(doc, response);
    sendCompressedJson(&server, response);
    response.clear();
}

void JaamWeb::handleUiSchemaControls() {
    setCrossOrigin();
    
    // Cache for 24 hours with hash-based ETag
    String etag = "\"" + String(ui_schema_controls_json_hash) + "\"";
    server.sendHeader("Cache-Control", "public, max-age=86400");
    server.sendHeader("ETag", etag);
    
    // Check If-None-Match for 304 response
    if (server.hasHeader("If-None-Match") && server.header("If-None-Match") == etag) {
        server.send(304);
        return;
    }
    
    WiFiClient client = server.client();
    if (!client || !client.connected()) {
        return;
    }
    
    server.sendHeader("Content-Encoding", "gzip");
    server.setContentLength(ui_schema_controls_json_gz_len);
    server.send_P(200, "application/json", (const char*)ui_schema_controls_json_gz, ui_schema_controls_json_gz_len);
}

void JaamWeb::buildUiSchemaControlsValues(JsonDocument& doc) {
    JsonArray values = doc["values"].to<JsonArray>();

    // Iterate through global parameter mappings and add values based on type
    for (const auto& mapping : ALL_PARAM_MAPPINGS) {
        JsonArray v = values.add<JsonArray>();
        v.add(mapping.name);
        
        switch (mapping.valueType) {
            case TYPE_INT:
                // Піни buzzer/DF у пресетних режимах (JAAM 3.0/3.2/3.2R) зашиті в прошивці, а збережене
                // значення лишається -1 (поля приховані). UI має бачити ефективні піни режиму, інакше
                // вибір джерела звуку блокується як «піни не задані».
                if (mapping.settingType == BUZZER_PIN) v.add(JaamHardware::getBuzzerPin());
                else if (mapping.settingType == DF_RX_PIN) v.add(JaamHardware::getDfRxPin());
                else if (mapping.settingType == DF_TX_PIN) v.add(JaamHardware::getDfTxPin());
                else v.add(settings->getInt(mapping.settingType));
                break;
            case TYPE_BOOL:
                v.add(settings->getBool(mapping.settingType));
                break;
            case TYPE_FLOAT:
                v.add(settings->getFloat(mapping.settingType));
                break;
            case TYPE_STRING:
                v.add(settings->getString(mapping.settingType));
                break;
            case TYPE_SPECIAL:
                // Handle special cases like firmware_id
                if (strcmp(mapping.name, "firmware_id") == 0) {
                    v.add(String(fwUpdate.getUpdateId()));
                }
                break;
        }
    }
}

void JaamWeb::handleUiSchemaControlsValues() {
    setCrossOrigin();
    
    // Prevent caching to ensure fresh values on every request
    server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    server.sendHeader("Pragma", "no-cache");
    server.sendHeader("Expires", "0");
    
    JsonDocument doc;
    buildUiSchemaControlsValues(doc);
    String response;
    serializeJson(doc, response);
    sendCompressedJson(&server, response);
    response.clear();
}

void JaamWeb::handleSettingsBackup() {
    if (settings == nullptr) {
        LOG.printf("[WEB] Settings is not set\n");
        server.send(500, "application/json", "{\"error\":\"Settings not initialized\"}");
        return;
    }

    setCrossOrigin();
    LOG.println("[WEB] Generating settings backup");

    // Get current timestamp for filename
    char timestamp[20];
    time_t now = time(nullptr);
    struct tm timeinfo;
    if (localtime_r(&now, &timeinfo)) {
        strftime(timestamp, sizeof(timestamp), "%Y%m%d_%H%M%S", &timeinfo);
    } else {
        snprintf(timestamp, sizeof(timestamp), "%lu", (unsigned long)now);
    }

    // Generate backup JSON using a custom Print stream
    class StringPrint : public Print {
    public:
        String str;
        size_t write(uint8_t c) override {
            str += (char)c;
            return 1;
        }
        size_t write(const uint8_t* buffer, size_t size) override {
            for (size_t i = 0; i < size; i++) {
                str += (char)buffer[i];
            }
            return size;
        }
    };
    
    StringPrint stream;
    settings->getSettingsBackup(&stream, fwVersion, chipId, timestamp);

    // Send as downloadable file
    String filename = "settings_backup_";
    filename += timestamp;
    filename += ".json";
    
    server.sendHeader("Content-Disposition", "attachment; filename=\"" + filename + "\"");
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", stream.str);
    
    LOG.printf("[WEB] Settings backup sent: %s (%d bytes)\n", filename.c_str(), stream.str.length());
}

void JaamWeb::handleSettingsRestore() {
    if (settings == nullptr) {
        LOG.printf("[WEB] Settings is not set\n");
        server.send(500, "application/json", "{\"error\":\"Settings not initialized\"}");
        return;
    }

    // Validate same-origin and CSRF protection BEFORE processing
    if (!validateMutatingRequest()) {
        return; // validateMutatingRequest already sent error response
    }

    setCrossOrigin();
    
    // Check Content-Length before processing to prevent memory exhaustion
    size_t contentLength = server.clientContentLength();
    if (contentLength > MAX_BACKUP_SIZE) {
        LOG.printf("[WEB] Backup payload too large: %d bytes (max %d)\n", contentLength, MAX_BACKUP_SIZE);
        server.send(413, "application/json", "{\"error\":\"Payload too large\"}");
        return;
    }
    
    // Check if we have the backup data in the POST body
    if (!server.hasArg("plain")) {
        LOG.println("[WEB] No backup data provided");
        server.send(400, "application/json", "{\"error\":\"No backup data provided\"}");
        return;
    }

    String backupData = server.arg("plain");
    
    // Double-check actual size matches Content-Length
    if (backupData.length() > MAX_BACKUP_SIZE) {
        LOG.printf("[WEB] Backup data too large: %d bytes (max %d)\n", backupData.length(), MAX_BACKUP_SIZE);
        server.send(413, "application/json", "{\"error\":\"Payload too large\"}");
        return;
    }
    
    LOG.printf("[WEB] Restoring settings from backup (%d bytes)\n", backupData.length());

    // Validate JSON structure with bounded memory allocation
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, backupData);
    if (error) {
        LOG.printf("[WEB] Invalid JSON: %s\n", error.c_str());
        server.send(400, "application/json", "{\"error\":\"Invalid JSON format\"}");
        return;
    }
    
    // Check if deserialization caused memory overflow
    if (doc.overflowed()) {
        LOG.printf("[WEB] JSON document capacity exceeded during deserialization\n");
        server.send(413, "application/json", "{\"error\":\"Backup data too complex\"}");
        return;
    }

    // Check if settings array exists
    if (!doc["settings"].is<JsonArray>()) {
        LOG.println("[WEB] Missing 'settings' key in backup");
        server.send(400, "application/json", "{\"error\":\"Invalid backup format\"}");
        return;
    }

    // Restore settings
    bool success = settings->restoreSettingsBackup(backupData.c_str());
    
    if (success) {
        LOG.println("[WEB] Settings restored successfully, scheduling system reconfiguration...");
        
        // Schedule full system reconfiguration asynchronously
        requestReconfigureAll();
        
        server.send(200, "application/json", "{\"success\":true,\"message\":\"Settings restored successfully\"}");
    } else {
        LOG.println("[WEB] Failed to restore settings");
        server.send(500, "application/json", "{\"error\":\"Failed to restore settings\"}");
    }
}

void JaamWeb::handleSettingsReset() {
    if (settings == nullptr) {
        LOG.printf("[WEB] Settings is not set\n");
        server.send(500, "application/json", "{\"error\":\"Settings not initialized\"}");
        return;
    }

    // Validate same-origin and CSRF protection BEFORE processing
    if (!validateMutatingRequest()) {
        return; // validateMutatingRequest already sent error response
    }

    setCrossOrigin();
    LOG.println("[WEB] Resetting all settings to defaults");

    bool success = settings->resetToDefaults();
    
    if (success) {
        LOG.println("[WEB] Settings reset successfully, restarting device...");

        server.send(200, "application/json", "{\"success\":true,\"message\":\"Settings reset to defaults, device will restart\"}");

        // Give time for response to be sent, then restart
        delay(100);
        requestRebootDevice();
    } else {
        LOG.println("[WEB] Failed to reset settings");
        server.send(500, "application/json", "{\"error\":\"Failed to reset settings\"}");
    }
}

// --- WiFi management handlers ---

void JaamWeb::handleWifiPage() {
    server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    server.sendHeader("Pragma", "no-cache");
    server.sendHeader("Expires", "0");
    server.sendHeader("Content-Encoding", "gzip");
    server.setContentLength(wifi_html_gz_len);
    server.send_P(200, "text/html", (const char*)wifi_html_gz, wifi_html_gz_len);
}

void JaamWeb::handleWifiNetworks() {
    setCrossOrigin();
    if (!wifi) {
        server.send(503, "application/json", "{\"error\":\"WiFi not available\"}");
        return;
    }
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    for (auto& n : wifi->getSavedNetworks()) {
        JsonObject obj = arr.add<JsonObject>();
        obj["ssid"] = n.ssid;
        obj["hasPassword"] = n.pass.length() > 0;
    }
    server.send(200, "application/json", doc.as<String>());
}

void JaamWeb::handleWifiAdd() {
    setCrossOrigin();
    if (!validateMutatingRequest()) return;
    if (!wifi) {
        server.send(503, "application/json", "{\"error\":\"WiFi not available\"}");
        return;
    }
    if (!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"error\":\"No body\"}");
        return;
    }
    if (server.arg("plain").length() > 256) {
        server.send(413, "application/json", "{\"error\":\"Body too large\"}");
        return;
    }
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, server.arg("plain"));
    if (err) {
        server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }
    String ssid = doc["ssid"].as<String>();
    String pass = doc["password"] | doc["pass"] | String("");
    if (ssid.length() == 0) {
        server.send(400, "application/json", "{\"error\":\"SSID required\"}");
        return;
    }
    if (!wifi->addNetwork(ssid, pass)) {
        server.send(409, "application/json", "{\"error\":\"Max networks reached\"}");
        return;
    }
    server.send(200, "application/json", "{\"success\":true}");
}

void JaamWeb::handleWifiRemove() {
    setCrossOrigin();
    if (!validateMutatingRequest()) return;
    if (!wifi) {
        server.send(503, "application/json", "{\"error\":\"WiFi not available\"}");
        return;
    }
    if (!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"error\":\"No body\"}");
        return;
    }
    if (server.arg("plain").length() > 128) {
        server.send(413, "application/json", "{\"error\":\"Body too large\"}");
        return;
    }
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, server.arg("plain"));
    if (err) {
        server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }
    String ssid = doc["ssid"].as<String>();
    if (ssid.length() == 0) {
        server.send(400, "application/json", "{\"error\":\"SSID required\"}");
        return;
    }
    if (!wifi->removeNetwork(ssid)) {
        server.send(404, "application/json", "{\"error\":\"Network not found\"}");
        return;
    }
    server.send(200, "application/json", "{\"success\":true}");
}

void JaamWeb::handleWifiScan() {
    setCrossOrigin();
    if (!validateMutatingRequest()) return;
    if (!wifi) {
        server.send(503, "application/json", "{\"error\":\"WiFi not available\"}");
        return;
    }
    wifi->startScan();
    server.send(200, "application/json", "{\"status\":\"scanning\"}");
}

void JaamWeb::handleWifiScanResults() {
    setCrossOrigin();
    if (!wifi) {
        server.send(503, "application/json", "{\"error\":\"WiFi not available\"}");
        return;
    }
    if (!wifi->isScanDone()) {
        server.send(202, "application/json", "{\"status\":\"scanning\"}");
        return;
    }
    JsonDocument doc;
    JsonArray arr = doc["networks"].to<JsonArray>();
    for (auto& net : wifi->getScanResults()) {
        JsonObject obj = arr.add<JsonObject>();
        obj["ssid"] = net.ssid;
        obj["rssi"] = net.rssi;
        obj["open"] = net.open;
    }
    server.send(200, "application/json", doc.as<String>());
}
