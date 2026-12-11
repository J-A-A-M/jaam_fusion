#pragma once
#include <string>
#include <map>
#include <set>
#include <utility>
#include <vector>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <SPIFFS.h>
#include "JaamLogs.h"
#include "JaamSettings.h"
#include "JaamWifi.h"
#include "JaamBattery.h"
#include "JaamStorage.h"
#include "JaamDisplay.h"
#include "JaamClimateSensor.h"
#include "JaamLightSensor.h"
#include "JaamHardware.h"
#include "JaamApi.h"
#include "JaamFirmwareUpdate.h"
#include "JaamConfig.h"
#include "JaamSound.h"


static const char* CUSTOM_MAP_PATH = "/custom_map.json";

// Alert priority order - from highest to lowest priority
static const int ALERT_PRIORITY_ORDER[] = {
    AlertModes::EXPLOSION, AlertModes::BALLISTIC, AlertModes::KABS, AlertModes::MISSILES,
    AlertModes::DRONES, AlertModes::RECON_DRONES, AlertModes::ALERT, AlertModes::ALERT_LOW
};
static const int ALERT_PRIORITY_COUNT = sizeof(ALERT_PRIORITY_ORDER) / sizeof(ALERT_PRIORITY_ORDER[0]);

// SVG Icons for system metrics (stored in PROGMEM to save RAM)
static const char ICON_MEMORY[] PROGMEM = "<svg class='metric-icon' viewBox='0 0 24 24'><path d='M5 3C3.89543 3 3 3.89543 3 5H1V7H3V9H1V11H3V13H1V15H3V17H1V19H3C3 20.1046 3.89543 21 5 21H9C10.1046 21 11 20.1046 11 19H13C13 20.1046 13.8954 21 15 21H19C20.1046 21 21 20.1046 21 19H23V17H21V15H23V13H21V11H23V9H21V7H23V5H21C21 3.89543 20.1046 3 19 3H15C13.8954 3 13 3.89543 13 5H11C11 3.89543 10.1046 3 9 3H5ZM11 7V9H13V7H11ZM11 11V13H13V11H11ZM11 15V17H13V15H11ZM5 5H9V19H5V5ZM15 5H19V19H15V5Z'/></svg>";
static const char ICON_CPU[] PROGMEM = "<svg class='metric-icon' viewBox='0 0 24 24'><path d='M7,2V4H6V6H4V7H2V9H4V11H2V13H4V15H2V17H4V18H6V20H7V22H9V20H11V22H13V20H15V22H17V20H18V18H20V17H22V15H20V13H22V11H20V9H22V7H20V6H18V4H17V2H15V4H13V2H11V4H9V2M8,6H16V18H8V6M10,8V16H14V8H10Z'/></svg>";
static const char ICON_CLOCK[] PROGMEM = "<svg class='metric-icon' viewBox='0 0 24 24'><path d='M12,2A10,10 0 0,1 22,12A10,10 0 0,1 12,22A10,10 0 0,1 2,12A10,10 0 0,1 12,2M12,4A8,8 0 0,0 4,12A8,8 0 0,0 12,20A8,8 0 0,0 20,12A8,8 0 0,0 12,4M12.5,7V12.25L17,14.92L16.25,16.15L11,13V7H12.5Z'/></svg>";
static const char ICON_WIFI[] PROGMEM = "<svg class='metric-icon' viewBox='-1.5 0 19 19'><path d='M14.897 7.404a.553.553 0 0 1-.392-.163 9.192 9.192 0 0 0-13.01 0 .554.554 0 1 1-.784-.783 10.3 10.3 0 0 1 14.578 0 .554.554 0 0 1-.392.946zm-2.172 2.172a.553.553 0 0 1-.392-.162 6.127 6.127 0 0 0-8.666 0 .554.554 0 0 1-.784-.784 7.23 7.23 0 0 1 10.233 0 .554.554 0 0 1-.391.946zm-2.173 2.173a.553.553 0 0 1-.392-.162 3.054 3.054 0 0 0-4.32 0 .554.554 0 1 1-.784-.784 4.163 4.163 0 0 1 5.888 0 .554.554 0 0 1-.392.946zm-1.141 2.048a1.403 1.403 0 1 1-1.403-1.403 1.403 1.403 0 0 1 1.403 1.403z'/></svg>";
static const char ICON_WS[] PROGMEM = "<svg class='metric-icon' viewBox='0 0 24 24'><path d='M12,2a7.71,7.71,0,0,0-1,15.37v.77h-1a1,1,0,0,0-1,1H2.35V21H9.11a1,1,0,0,0,1,1h3.86a1,1,0,0,0,1-1h6.76V19.11H14.89a1,1,0,0,0-1-1H13v-.77A7.71,7.71,0,0,0,12,2m0,1.67a15.43,15.43,0,0,1,1.21,2.9H10.81A15.83,15.83,0,0,1,12,3.67m-2.15.42a14,14,0,0,0-1,2.48H7A5.78,5.78,0,0,1,9.88,4.09m4.3,0A5.73,5.73,0,0,1,17,6.57H15.17a13,13,0,0,0-1-2.47m-8,4.4H8.48a7.48,7.48,0,0,0-.07,1,7.77,7.77,0,0,0,.07,1H6.33a5.23,5.23,0,0,1-.09-1,5,5,0,0,1,.09-1m3.74,0h3.58a7.48,7.48,0,0,1,.07,1,7.77,7.77,0,0,1-.07,1H10.41a7.77,7.77,0,0,1-.07-1,7.48,7.48,0,0,1,.07-1m5.45,0h1.87a5,5,0,0,1,.09,1,5.23,5.23,0,0,1-.09,1H15.58a7.77,7.77,0,0,0,.07-1,7.48,7.48,0,0,0-.07-1m-8.4,3.85h1.7a13.53,13.53,0,0,0,1,2.47A5.76,5.76,0,0,1,7,12.35m4,0h2.2A15.43,15.43,0,0,1,12,15.25a15.83,15.83,0,0,1-1.22-2.9m4.36,0H17a5.75,5.75,0,0,1-2.85,2.48A13.41,13.41,0,0,0,15.17,12.35Z'/></svg>";
static const char ICON_BATTERY[] PROGMEM = "<svg class='metric-icon' viewBox='0 0 24 24'><path d='M16.67,4H15V2H9V4H7.33A1.33,1.33 0 0,0 6,5.33V20.67C6,21.4 6.6,22 7.33,22H16.67A1.33,1.33 0 0,0 18,20.67V5.33C18,4.6 17.4,4 16.67,4Z' /></svg>";
static const char ICON_TEMPERATURE[] PROGMEM = "<svg class='metric-icon' viewBox='0 0 24 24'><path d='M15,13V5A3,3 0 0,0 9,5V13A5,5 0 1,0 15,13M12,4A1,1 0 0,1 13,5V8H11V5A1,1 0 0,1 12,4Z' /></svg>";
static const char ICON_HUMIDITY[] PROGMEM = "<svg class='metric-icon' viewBox='0 0 24 24'><path d='M12,3.25C12,3.25 6,10 6,14C6,17.32 8.69,20 12,20A6,6 0 0,0 18,14C18,10 12,3.25 12,3.25Z' /></svg>";
static const char ICON_PRESSURE[] PROGMEM = "<svg class='metric-icon' viewBox='0 0 24 24'><path d='M6,14A1,1 0 0,1 7,13A1,1 0 0,1 8,14A5,5 0 0,0 13,19A1,1 0 0,1 12,20A1,1 0 0,1 11,19A7,7 0 0,1 4,12A1,1 0 0,1 5,11A1,1 0 0,1 6,12M17,10A2,2 0 0,1 19,12A7,7 0 0,1 12,19A2,2 0 0,1 10,17A4,4 0 0,0 14,13A2,2 0 0,1 12,11A2,2 0 0,1 14,9A4,4 0 0,0 10,5A2,2 0 0,1 12,3A7,7 0 0,1 19,10A2,2 0 0,1 17,12A2,2 0 0,1 15,10H17Z' /></svg>";
static const char ICON_LIGHT[] PROGMEM = "<svg class='metric-icon' viewBox='0 0 24 24'><path d='M9,21H15V19H9V21M12,2A7,7 0 0,0 5,9C5,11.38 6.19,13.47 8,14.74V17H16V14.74C17.81,13.47 19,11.38 19,9A7,7 0 0,0 12,2Z' /></svg>";
static const char ICON_USERS[] PROGMEM = "<svg class='metric-icon' viewBox='0 0 24 24'><path d='M12,4A4,4 0 0,1 16,8A4,4 0 0,1 12,12A4,4 0 0,1 8,8A4,4 0 0,1 12,4M12,14C16.42,14 20,15.79 20,18V20H4V18C4,15.79 7.58,14 12,14Z' /></svg>";
static const char ICON_VERSION[] PROGMEM = "<svg class='metric-icon' viewBox='0 0 24 24'><path d='M18,18H6V6H18M18,4H6A2,2 0 0,0 4,6V18A2,2 0 0,0 6,20H18A2,2 0 0,0 20,18V6A2,2 0 0,0 18,4M8,8H10V10H8M8,12H10V14H8M8,16H10V18H8M16,8V10H12V8M16,12V14H12V12M16,16V18H12V16Z' /></svg>";
static const char ICON_DFPLAYER[] PROGMEM = "<svg class='metric-icon' viewBox='0 0 24 24'><path d='M21,3V15.5A3.5,3.5 0 0,1 17.5,19A3.5,3.5 0 0,1 14,15.5A3.5,3.5 0 0,1 17.5,12C18.04,12 18.55,12.12 19,12.34V6.47L9,8.6V17.5A3.5,3.5 0 0,1 5.5,21A3.5,3.5 0 0,1 2,17.5A3.5,3.5 0 0,1 5.5,14C6.04,14 6.55,14.12 7,14.34V6L21,3Z' /></svg>";

// Utility function: get event type name for display
inline const char* getEventTypeName(int8_t eventType) {
    switch (eventType) {
        case AlertModes::NO_ALERT:
            return "ВІДБІЙ";
        case AlertModes::ALERT:
            return "ТРИВОГА";
        case AlertModes::ALERT_LOW:
            return "ТРИВОГА";
        case AlertModes::DRONES:
            return "БПЛА";
        case AlertModes::MISSILES:
            return "РАКЕТИ";
        case AlertModes::KABS:
            return "КАБ";
        case AlertModes::BALLISTIC:
            return "БАЛЛІСТИКА";
        case AlertModes::EXPLOSION:
            return "ВИБУХИ";
        case AlertModes::RECON_DRONES:
            return "РОЗВІДКА БПЛА";
        default:
            return "НЕВІДОМО";
    }
}

// Utility function: get SettingListItem by ID from array
inline SettingListItem* getSettingItemById(SettingListItem* items, int count, int id) {
    for (int i = 0; i < count; i++) {
        if (items[i].id == id) {
            return &items[i];
        }
    }
    return nullptr;
}

// External variables declarations
extern time_t                         lastWebsocketConnectTime;
extern uint8_t                          temperatureFlat[]; // weather: encoded temp по позиції в currentMap.meta (TEMP_NO_DATA = немає)
extern uint8_t                          energyFlat[];    // energy: flat по позиції в currentMap.meta (0 = немає даних)
extern uint16_t                         radiationFlat[]; // radiation: flat нЗв/год по позиції в currentMap.meta (0 = немає даних)
extern int                              weatherAutoMinTemp;
extern int                              weatherAutoMaxTemp;
extern bool                             weatherAutoBoundsValid;
extern uint16_t                         alertsFlat[MAX_REGIONS + 1];
extern int8_t                           ledBitCache[MAX_LEDS_STRIP_MAIN];
extern bool                              ledHomeDistrictCache[MAX_LEDS_STRIP_MAIN];
extern JaamSettings                     settings;
extern JaamFirmwareUpdate               fwUpdate;
extern JaamBattery                      battery;
extern JaamStorage                      storage;
extern JaamDisplay                      display;
extern JaamWifi                         wifi;
extern bool                             websocketConnected;
extern JaamApi                          api;
extern JaamHardware                     hardware;

// Current region map (flat array format)
struct CurrentRegionMap {
    RegionLedMapMeta* meta = nullptr;
    uint16_t* leds = nullptr;
    size_t size = 0;
    size_t ledsTotal = 0;
};
extern CurrentRegionMap                 currentMap;

extern uint32_t                         bgLedColors[MAX_LEDS_STRIP_BG];
extern JaamClimateSensor                climate;
extern JaamLightSensor                  lightSensor;
extern int                              prevMapMode;

struct LedBit {
    int highest_bit;
    uint16_t region_id;
};

// ==============================================================================
// Helper функції для роботи з flat array maps (currentMap)
// ==============================================================================

// Звільнити пам'ять currentMap
inline void freeCurrentMap() {
    if (currentMap.meta) {
        delete[] currentMap.meta;
        currentMap.meta = nullptr;
    }
    if (currentMap.leds) {
        delete[] currentMap.leds;
        currentMap.leds = nullptr;
    }
    currentMap.size = 0;
    currentMap.ledsTotal = 0;
}

// Виділити пам'ять для currentMap
inline bool allocCurrentMap(size_t metaCount, size_t ledsTotal) {
    freeCurrentMap();
    
    if (metaCount == 0 || ledsTotal == 0) {
        return false;
    }
    
    currentMap.meta = new (std::nothrow) RegionLedMapMeta[metaCount];
    currentMap.leds = new (std::nothrow) uint16_t[ledsTotal];
    
    if (!currentMap.meta || !currentMap.leds) {
        freeCurrentMap();
        LOG.println("[ERROR] Failed to allocate memory for currentMap");
        return false;
    }
    
    currentMap.size = metaCount;
    currentMap.ledsTotal = ledsTotal;
    return true;
}

// Скопіювати дані в currentMap
inline void copyToCurrentMap(
    const RegionLedMapMeta* srcMeta, 
    const uint16_t* srcLeds,
    size_t metaCount
) {
    if (!currentMap.meta || !currentMap.leds || !srcMeta || !srcLeds) {
        return;
    }
    
    // Копіюємо метадані
    memcpy(currentMap.meta, srcMeta, metaCount * sizeof(RegionLedMapMeta));
    
    // Підраховуємо загальну кількість LED і копіюємо
    size_t totalLeds = 0;
    for (size_t i = 0; i < metaCount; i++) {
        totalLeds += srcMeta[i].led_count;
    }
    
    if (totalLeds <= currentMap.ledsTotal) {
        memcpy(currentMap.leds, srcLeds, totalLeds * sizeof(uint16_t));
    }
}

// Знайти метадані регіону по region_id
inline const RegionLedMapMeta* findRegionMeta(uint16_t regionId) {
    for (size_t i = 0; i < currentMap.size; i++) {
        if (currentMap.meta[i].region_id == regionId) {
            return &currentMap.meta[i];
        }
    }
    return nullptr;
}

// Отримати масив LED позицій для region meta entry
inline const uint16_t* getRegionLeds(const RegionLedMapMeta* meta) {
    if (!meta || !currentMap.leds) {
        return nullptr;
    }
    return &currentMap.leds[meta->start_index];
}

// Отримати кількість LED для регіону
inline uint8_t getRegionLedCount(const RegionLedMapMeta* meta) {
    return meta ? meta->led_count : 0;
}

// Швидкий пошук регіону в flat array по region_id
inline const RegionLedMapMeta* findRegionInFlat(
    uint16_t regionId, 
    const RegionLedMapMeta* meta,
    size_t metaCount
) {
    for (size_t i = 0; i < metaCount; i++) {
        if (meta[i].region_id == regionId) {
            return &meta[i];
        }
    }
    return nullptr;
}

enum ServiceLed {
    POWER,
    WIFI,
    DATA,
    API,
    UPD_AVAILABLE
};

// Add memory monitoring function
inline void logMemoryUsage(const char* context) {
    size_t freeHeap = ESP.getFreeHeap();
    size_t totalHeap = ESP.getHeapSize();
    size_t usedHeap = totalHeap - freeHeap;
    size_t maxBlock = ESP.getMaxAllocHeap();
    
    LOG.printf("[MEMORY] %s - Used: %u bytes, Free: %u bytes, Total: %u bytes, Max block: %u bytes\n", 
              context, usedHeap, freeHeap, totalHeap, maxBlock);
    
    // Warning if free heap is getting low
    if (freeHeap < 10000) {
        LOG.printf("[MEMORY] WARNING: Low memory! Only %u bytes free\n", freeHeap);
    }
    
    // Warning if fragmentation is high
    // if (maxBlock < freeHeap * 0.7) {
    //     LOG.printf("[MEMORY] WARNING: High fragmentation! Max block: %u, Free: %u\n", maxBlock, freeHeap);
    // }
}
  
static float roundToDecimal(float value, int decimals) {
    if (decimals < 0) decimals = 0;
    if (decimals > 3) decimals = 3; 
    static const float mults[] = {1.0f, 10.0f, 100.0f, 1000.0f};
    float m = mults[decimals];
    float scaled = value * m;
    return (float)((int)(scaled + (scaled >= 0.0f ? 0.5f : -0.5f))) / m;
}

// Генерація customMap (викликається окремо при зміні налаштувань)
// Генерація currentMap (викликається окремо при зміні налаштувань)
inline void generateCurrentRegionMap(JaamHardware& hardwareConfig) {
    int hardware = settings.getInt(HARDWARE);

    // Отримуємо flat array дані для вибраного hardware
    const RegionLedMapMeta* meta = nullptr;
    const uint16_t* positions = nullptr;
    size_t metaCount = 0;
    
    if (hardware == HARDWARE::CUSTOM_MAPPING) {
        // Спробувати завантажити custom map з storage
        RegionLedMapMeta* customMeta = nullptr;
        uint16_t* customLeds = nullptr;
        size_t customCount = 0;
        size_t customTotal = 0;
        
        if (storage.loadCurrentMap(customMeta, customLeds, customCount, customTotal)) {
            // Успішно завантажили custom map
            freeCurrentMap();
            currentMap.meta = customMeta;
            currentMap.leds = customLeds;
            currentMap.size = customCount;
            currentMap.ledsTotal = customTotal;
            LOG.printf("[INIT] Loaded custom map: %zu regions, %zu LEDs total\n", currentMap.size, customTotal);
            return;
        } else {
            // Не вдалось завантажити, використовуємо за замовчуванням
            LOG.printf("[INIT] Failed to load custom map, using default ODESA_WITH_KYIV\n");
            meta = REGION_MAP_META_ODESA_WITH_KYIV;
            positions = REGION_MAP_LEDS_ODESA_WITH_KYIV;
            metaCount = STATE_MAP_LED_ODESA_WITH_KYIV_SIZE;
        }
    } else {
        switch (hardware) {
            case HARDWARE::JAAM_3_0:
                meta = REGION_MAP_META_JAAM_3_0;
                positions = REGION_MAP_LEDS_JAAM_3_0;
                metaCount = REGION_MAP_JAAM_3_0_SIZE;
                break;
            case HARDWARE::JAAM_3_2:
                meta = REGION_MAP_META_JAAM_3_2;
                positions = REGION_MAP_LEDS_JAAM_3_2;
                metaCount = REGION_MAP_JAAM_3_2_SIZE;
                break;
            case HARDWARE::JAAM_3_2_REGIONS:
                meta = REGION_MAP_META_JAAM_3_2_REGIONS;
                positions = REGION_MAP_LEDS_JAAM_3_2_REGIONS;
                metaCount = REGION_MAP_JAAM_3_2_REGIONS_SIZE;
                break;
            case HARDWARE::ODESA_KYIV:
            case HARDWARE::JAAM_1_3:
            case HARDWARE::JAAM_2_1:
                meta = REGION_MAP_META_ODESA_WITH_KYIV;
                positions = REGION_MAP_LEDS_ODESA_WITH_KYIV;
                metaCount = STATE_MAP_LED_ODESA_WITH_KYIV_SIZE;
                break;
            case HARDWARE::ODESA:
                meta = REGION_MAP_META_ODESA_WITHOUT_KYIV;
                positions = REGION_MAP_LEDS_ODESA_WITHOUT_KYIV;
                metaCount = STATE_MAP_LED_ODESA_WITHOUT_KYIV_SIZE;
                break;
            case HARDWARE::ZAKARPATTIA_KYIV:
                meta = REGION_MAP_META_TRANSCARPATHIA_WITH_KYIV;
                positions = REGION_MAP_LEDS_TRANSCARPATHIA_WITH_KYIV;
                metaCount = STATE_MAP_LED_TRANSCARPATHIA_WITH_KYIV_SIZE;
                break;
            case HARDWARE::ZAKARPATTIA:
                meta = REGION_MAP_META_TRANSCARPATHIA_WITHOUT_KYIV;
                positions = REGION_MAP_LEDS_TRANSCARPATHIA_WITHOUT_KYIV;
                metaCount = STATE_MAP_LED_TRANSCARPATHIA_WITHOUT_KYIV_SIZE;
                break;
            default:
                meta = REGION_MAP_META_ODESA_WITH_KYIV;
                positions = REGION_MAP_LEDS_ODESA_WITH_KYIV;
                metaCount = STATE_MAP_LED_ODESA_WITH_KYIV_SIZE;
                break;
        }
    }
    
    // Підрахуємо загальну кількість LED
    size_t totalLeds = 0;
    for (size_t i = 0; i < metaCount; i++) {
        totalLeds += meta[i].led_count;
    }
    
    // Виділяємо пам'ять і копіюємо дані
    if (allocCurrentMap(metaCount, totalLeds)) {
        copyToCurrentMap(meta, positions, metaCount);
        LOG.printf("[INIT] Loaded region map: %zu regions, %zu LEDs total\n", currentMap.size, totalLeds);
    } else {
        LOG.println("[ERROR] Failed to load region map");
    }
}

// Генерація bgLedColors (викликається при ініціалізації)
inline void generateBgLedColorsMap() {
    // Очистити масив кольорів
    memset(bgLedColors, 0, sizeof(bgLedColors));
    
    int bgLedCount = hardware.getBgLedsCount();
    if (bgLedCount <= 0 || bgLedCount > MAX_LEDS_STRIP_BG) {
        LOG.printf("[INIT] BG LED count not configured or invalid.\n");
        return;
    }
    
    // Спробувати завантажити кольори з файлу
    uint32_t* tempColors = new uint32_t[bgLedCount];
    int actualCount = 0;
    
    if (storage.loadBgLedColors(tempColors, bgLedCount, actualCount)) {
        // Копіюємо завантажені кольори
        for (int i = 0; i < bgLedCount; ++i) {
            if (i < actualCount) {
                bgLedColors[i] = tempColors[i];
            } else {
                bgLedColors[i] = 0x000000; // Чорний за замовчуванням
            }
        }
        LOG.printf("[INIT] Loaded %d BG LED colors from file.\n", actualCount);
    } else {
        // Встановити всі кольори чорними за замовчуванням
        for (int i = 0; i < bgLedCount; ++i) {
            bgLedColors[i] = 0x000000;
        }
        LOG.printf("[INIT] Set %d BG LED colors to default black.\n", bgLedCount);
    }
    
    delete[] tempColors;
}

// Отримати колір для конкретного LED
inline uint32_t getBgLedColor(int ledIndex) {
    int bgLedCount = hardware.getBgLedsCount();
    if (ledIndex >= 0 && ledIndex < bgLedCount && ledIndex < MAX_LEDS_STRIP_BG) {
        return bgLedColors[ledIndex];
    }
    return 0x000000; // Чорний за замовчуванням для неіснуючих LED
}

// Отримати регіон по region_id
inline const RegionLedMapMeta* getRegionEntry(uint16_t region_id) {
    return findRegionMeta(region_id);
}

// Пошук усіх region_id по led_position
inline std::vector<uint16_t> getRegionsForLed(int led_position) {
    std::vector<uint16_t> regions;
    for (size_t i = 0; i < currentMap.size; ++i) {
        const RegionLedMapMeta& meta = currentMap.meta[i];
        const uint16_t* leds = getRegionLeds(&meta);
        for (uint8_t j = 0; j < meta.led_count; ++j) {
            if (leds[j] == led_position) {
                regions.push_back(meta.region_id);
                break;  // No need to check other LEDs in this region
            }
        }
    }
    return regions;
}

// Визначення кольору прапора України для регіону
// Для деяких областей - конкретні райони СИНІ, решта жовті
// Для інших областей - повністю СИНІ як раніше
inline uint32_t getFlagColorForRegion(uint16_t region_id) {
    // ===== ОБЛАСТІ З СЕЛЕКТИВНИМ МАППІНГОМ =====
    
    // Львівська: тільки СИНІ райони: Яворівський(93), Червоноградський(92), Золочівський(94), Львівський(90), Львів(845)
    // Решта районів Львівської - жовті
    if (region_id == 93 || region_id == 92 || region_id == 94 || region_id == 90 || region_id == 845) 
        return DefaultColors::FLAG_BLUE;
    if ((region_id >= 88 && region_id <= 94) || region_id == 845)  // Це все райони Львівської
        return DefaultColors::FLAG_YELLOW;
    
    // Тернопільська: тільки Кременецький(120) - синій, решта жовті
    if (region_id == 120) 
        return DefaultColors::FLAG_BLUE;
    if (region_id >= 119 && region_id <= 121)  // Райони Тернопільської
        return DefaultColors::FLAG_YELLOW;
    
    // Хмельницька: тільки Шепетівський(136) - синій, решта жовті
    if (region_id == 136) 
        return DefaultColors::FLAG_BLUE;
    if (region_id >= 133 && region_id <= 139)  // Райони Хмельницької
        return DefaultColors::FLAG_YELLOW;
    
    // Вінницька: тільки Хмільницький(34) - синій, решта жовті
    if (region_id == 34) 
        return DefaultColors::FLAG_BLUE;
    if (region_id >= 33 && region_id <= 36)  // Райони Вінницької
        return DefaultColors::FLAG_YELLOW;
    
    // Черкаська: тільки Золотоніський(153), Черкаський(152), Черкаси(1473) - сині, решта жовті
    if (region_id == 153 || region_id == 152 || region_id == 1473) 
        return DefaultColors::FLAG_BLUE;
    if ((region_id >= 150 && region_id <= 153) || region_id == 1473)  // Райони Черкаської
        return DefaultColors::FLAG_YELLOW;
    
    // Донецька: тільки Краматорський(50), Бахмутський(54) - сині, решта жовті
    if (region_id == 50 || region_id == 54) 
        return DefaultColors::FLAG_BLUE;
    if (region_id >= 49 && region_id <= 56)  // Райони Донецької
        return DefaultColors::FLAG_YELLOW;
    
    // Луганська: тільки Сватівський(85), Старобільський(86), Щастинський(87), Сєвєродонецький(84) - сині, решта жовті
    if (region_id == 84 || region_id == 85 || region_id == 86 || region_id == 87) 
        return DefaultColors::FLAG_BLUE;
    
    // ===== ОБЛАСТІ БЕЗ ЗМІН (Повністю СИНІ як раніше) =====
    // Волинська, Рівненська, Житомирська, Київська, Чернігівська, Сумська, Полтавська, Харківська
    
    // Самі області + їх райони (як було):
    if (region_id == 8 || region_id == 5 || region_id == 10 ||
        region_id == 14 || region_id == 25 || region_id == 20 ||
        region_id == 19 || region_id == 22) return DefaultColors::FLAG_BLUE;
    
    // Волинська область - райони: 38-41, м. Луцьк: 225
    if ((region_id >= 38 && region_id <= 41) || region_id == 225) return DefaultColors::FLAG_BLUE;
    
    // Рівненська область - райони: 110-113, м. Рівне: 1133
    if ((region_id >= 110 && region_id <= 113) || region_id == 1133) return DefaultColors::FLAG_BLUE;
    
    // Житомирська область - райони: 57-60, м. Житомир: 442
    if ((region_id >= 57 && region_id <= 60) || region_id == 442) return DefaultColors::FLAG_BLUE;
    
    // Київська область - райони: 73-79 + м. Київ: 31
    if ((region_id >= 73 && region_id <= 79) || region_id == 31) return DefaultColors::FLAG_BLUE;
    
    // Чернігівська область - райони: 140-144, м. Чернігів: 1591
    if ((region_id >= 140 && region_id <= 144) || region_id == 1591) return DefaultColors::FLAG_BLUE;
    
    // Сумська область - райони: 114-118, м. Суми: 1187
    if ((region_id >= 114 && region_id <= 118) || region_id == 1187) return DefaultColors::FLAG_BLUE;
    
    // Полтавська область - райони: 106-109, м. Полтава: 1060
    if ((region_id >= 106 && region_id <= 109) || region_id == 1060) return DefaultColors::FLAG_BLUE;
    
    // Харківська область - райони: 122-128, м. Харків: 1293
    if ((region_id >= 122 && region_id <= 128) || region_id == 1293) return DefaultColors::FLAG_BLUE;
    
    // Всі інші регіони - жовтий (південні області без змін)
    return DefaultColors::FLAG_YELLOW;
}

// перевірка вільної пам'яті і порівняння з останнєю перевіркою
inline void checkFreeHeap(const char* label) {
    static size_t lastUsedHeap = 0; 
    size_t usedHeap = ESP.getHeapSize() - ESP.getFreeHeap();
    int heapDiff = lastUsedHeap > 0 ? (int)usedHeap - (int)lastUsedHeap : 0;
    
    if (lastUsedHeap > 0) {
        LOG.printf("[MEMORY] Used heap after %s: %u bytes (change: %+d bytes)\n", 
                  label, usedHeap, heapDiff);
    } else {
        LOG.printf("[MEMORY] Used heap after %s: %u bytes\n", label, usedHeap);
    }
    
    lastUsedHeap = usedHeap;
}

inline bool isAlertBitEnabled(int bit) {
    if (bit == AlertModes::ALERT) return true;
    if (bit == AlertModes::ALERT_LOW) return true;
    if (bit == AlertModes::DRONES) return settings.getBool(ENABLE_DRONES);
    if (bit == AlertModes::MISSILES) return settings.getBool(ENABLE_MISSILES);
    if (bit == AlertModes::KABS) return settings.getBool(ENABLE_KABS);
    if (bit == AlertModes::BALLISTIC) return settings.getBool(ENABLE_BALLISTIC);
    if (bit == AlertModes::EXPLOSION) return settings.getBool(ENABLE_EXPLOSIONS);
    if (bit == AlertModes::RECON_DRONES) return settings.getBool(ENABLE_RECON_DRONES);
    return false;
}

// Функція для пошуку номеру найстаршого дозволеного біту в 16-бітному числі
inline int findHighestExistingAndEnabledBit(uint16_t value, bool checkAirAlert = true) {
    if (value == 0) return AlertModes::NO_ALERT; // Повертаємо -1 як індикатор відсутності бітів


    // Перевіряємо наявність біта "висока тривога" або "тиха тривога".
    // Legacy-біт (AlertModes::LEGACY_ALERT) від старих прошивок тут ігнорується.
    if (!(value & (1 << AlertModes::ALERT)) && !(value & (1 << AlertModes::ALERT_LOW)) && checkAirAlert) {
        return AlertModes::NO_ALERT; // Жоден з air-alert бітів не встановлений і потрібна перевірка — повертаємо -1
    }

    // Пошук найвищого дозволеного біту за пріоритетом
    for (int i = 0; i < ALERT_PRIORITY_COUNT; ++i) {
        int bit = ALERT_PRIORITY_ORDER[i];
        if (value & (1 << bit)) {
            // Перевіряємо чи дозволено показувати цей тип тривоги
            bool is_enabled = isAlertBitEnabled(bit);
                     
            // Якщо тип тривоги дозволено показувати - повертаємо його
            if (is_enabled) {
                return bit;
            }
        }
    }
    
    return AlertModes::NO_ALERT; // Жоден з дозволених пріоритетних бітів не встановлений
}

// Функція для порівняння пріоритетів двох бітів (повертає true, якщо bit1 має вищий пріоритет за bit2)
inline bool hasHigherPriority(int bit1, int bit2) {
    if (bit1 == AlertModes::NO_ALERT) return false;
    if (bit2 == AlertModes::NO_ALERT) return true;
    if (bit1 == bit2) return true;
    
    // Знаходимо індекси в масиві пріоритетів
    int index1 = AlertModes::NO_ALERT, index2 = AlertModes::NO_ALERT;
    for (int i = 0; i < ALERT_PRIORITY_COUNT; ++i) {
        if (ALERT_PRIORITY_ORDER[i] == bit1) index1 = i;
        if (ALERT_PRIORITY_ORDER[i] == bit2) index2 = i;
    }
    
    // Менший індекс означає вищий пріоритет
    return index1 != AlertModes::NO_ALERT && index2 != AlertModes::NO_ALERT && index1 < index2;
}

// ─── Flat-версії (без heap, для нового обробника TYPE_ALERTS_BATCH) ──────────

// alertsFlat індексується саме цим значенням — НЕ region_id напряму,
// бо region_id є довільним числом (3..9999), а не порядковим індексом.
// Повертає позицію регіону в currentMap.meta (0..currentMap.size-1), або -1 якщо не знайдено.
inline int getRegionFlatIdx(uint16_t region_id) {
    for (size_t i = 0; i < currentMap.size; ++i) {
        if (currentMap.meta[i].region_id == region_id) {
            return (int)i;
        }
    }
    return AlertModes::NO_ALERT;
}

// Пошук усіх region_id для led_position без heap-алокації.
// Записує region_id у out[], повертає кількість знайдених.
inline int getRegionsForLedStatic(int led_position, uint16_t* out, int max_out) {
    int count = 0;
    for (size_t i = 0; i < currentMap.size && count < max_out; ++i) {
        const RegionLedMapMeta& meta = currentMap.meta[i];
        const uint16_t* leds = getRegionLeds(&meta);
        for (uint8_t j = 0; j < meta.led_count; ++j) {
            if (leds[j] == led_position) {
                out[count++] = meta.region_id;
                break;
            }
        }
    }
    return count;
}

// Перевіряє, чи LED належить до домашнього регіону (HOME_DISTRICT) — O(1) через ledHomeDistrictCache.
inline bool isLedInHomeDistrict(int led_position) {
    if (led_position < 0 || led_position >= MAX_LEDS_STRIP_MAIN) return false;
    return ledHomeDistrictCache[led_position];
}

// Перераховує ledHomeDistrictCache для поточної currentMap і HOME_DISTRICT.
// Викликати після зміни region-мапи (generateCurrentRegionMap) і після зміни HOME_DISTRICT.
inline void rebuildLedHomeDistrictCache() {
    uint16_t homeDistrict = (uint16_t)settings.getInt(HOME_DISTRICT);
    memset(ledHomeDistrictCache, 0, sizeof(ledHomeDistrictCache));
    const RegionLedMapMeta* meta = findRegionMeta(homeDistrict);
    if (!meta) return;
    const uint16_t* leds = getRegionLeds(meta);
    for (uint8_t j = 0; j < meta->led_count; ++j) {
        int led = (int)leds[j];
        if (led >= 0 && led < MAX_LEDS_STRIP_MAIN) {
            ledHomeDistrictCache[led] = true;
        }
    }
}

// Повертає найвищий priority-bit для LED використовуючи alertsFlat (без heap).
// out_region — сюди записується region_id, який дає цей bit (або 0 якщо немає).
inline int findHighestBitForLedFlat(int position, uint16_t* out_region = nullptr) {
    uint16_t region_buf[16];
    int region_count = getRegionsForLedStatic(position, region_buf, 16);

    int      best_bit    = AlertModes::NO_ALERT;
    uint16_t best_region = 0;

    for (int i = 0; i < region_count; ++i) {
        uint16_t rid = region_buf[i];
        int idx = getRegionFlatIdx(rid);  // позиція в currentMap.meta (не region_id!)
        if (idx < 0) continue;
        uint16_t flags = alertsFlat[idx];
        if (flags == 0) continue;
        int bit = findHighestExistingAndEnabledBit(flags);
        if (bit != AlertModes::NO_ALERT && (best_bit == AlertModes::NO_ALERT || hasHigherPriority(bit, best_bit))) {
            best_bit    = bit;
            best_region = rid;
        }
    }

    if (out_region) *out_region = best_region;
    return best_bit;
}

// Повертає сирі flags16 регіону з alertsFlat (0, якщо регіон не знайдено / немає тривог).
inline uint16_t getRegionFlags16(uint16_t region_id) {
    int idx = getRegionFlatIdx(region_id);
    return (idx >= 0) ? alertsFlat[idx] : 0;
}

// Повертає найвищий priority-bit для регіону з alertsFlat (без heap).
inline int findHighestBitForRegionFlat(uint16_t region_id) {
    int idx = getRegionFlatIdx(region_id);
    if (idx < 0) return AlertModes::NO_ALERT;
    uint16_t flags = alertsFlat[idx];
    return (flags != 0) ? findHighestExistingAndEnabledBit(flags) : AlertModes::NO_ALERT;
}

// Заповнює ledBitCache з поточного стану alertsFlat.
// Викликати після init-фетчу і після reconnect.
inline void rebuildLedBitCache() {
    for (int led = 0; led < MAX_LEDS_STRIP_MAIN; ++led) {
        ledBitCache[led] = (int8_t)findHighestBitForLedFlat(led);
    }
}


// Add function to force memory cleanup
inline void forceMemoryCleanup(const char* context) {
    LOG.printf("[MEMORY] Forcing cleanup at: %s\n", context);
    size_t before = ESP.getFreeHeap();
    
    // Force yield to system
    yield();
    delay(50);
    
    // Check if memory was reclaimed
    size_t after = ESP.getFreeHeap();
    if (after > before) {
        LOG.printf("[MEMORY] Cleanup successful: %d bytes reclaimed\n", (int)(after - before));
    } else {
        LOG.printf("[MEMORY] Cleanup completed: no additional memory reclaimed\n");
    }
}

// Add function to defragment memory by forcing garbage collection
inline void defragmentMemory(const char* context) {
    LOG.printf("[MEMORY] Starting defragmentation at: %s\n", context);
    size_t beforeFree = ESP.getFreeHeap();
    size_t beforeMaxBlock = ESP.getMaxAllocHeap();
    
    // Multiple yields and delays to allow system cleanup
    for (int i = 0; i < 5; i++) {
        yield();
        delay(20);
    }
    
    // Try to trigger garbage collection by allocating and freeing small blocks
    void* tempPtrs[10];
    for (int i = 0; i < 10; i++) {
        tempPtrs[i] = malloc(100);
        if (tempPtrs[i]) {
            free(tempPtrs[i]);
            tempPtrs[i] = nullptr;
        }
        yield();
    }
    
    size_t afterFree = ESP.getFreeHeap();
    size_t afterMaxBlock = ESP.getMaxAllocHeap();
    
    LOG.printf("[MEMORY] Defrag result - Free: %u->%u (%+d), MaxBlock: %u->%u (%+d)\n", 
              beforeFree, afterFree, (int)(afterFree - beforeFree),
              beforeMaxBlock, afterMaxBlock, (int)(afterMaxBlock - beforeMaxBlock));
}

// Check if memory allocation is likely to succeed
inline bool canAllocateMemory(size_t size, const char* context) {
    size_t maxBlock = ESP.getMaxAllocHeap();
    bool canAlloc = maxBlock >= size;
    
    if (!canAlloc) {
        LOG.printf("[MEMORY] %s - Cannot allocate %u bytes, max block: %u\n", 
                  context, size, maxBlock);
        
        // Try defragmentation if allocation would fail
        defragmentMemory(context);
        
        // Check again after defragmentation
        maxBlock = ESP.getMaxAllocHeap();
        canAlloc = maxBlock >= size;
        
        if (canAlloc) {
            LOG.printf("[MEMORY] %s - After defrag can allocate %u bytes, max block: %u\n", 
                      context, size, maxBlock);
        } else {
            LOG.printf("[MEMORY] %s - Still cannot allocate %u bytes after defrag, max block: %u\n", 
                      context, size, maxBlock);
        }
    }
    
    return canAlloc;
}

// Enhanced memory logging with fragmentation analysis
inline void analyzeMemoryFragmentation(const char* context) {
    size_t freeHeap = ESP.getFreeHeap();
    size_t maxBlock = ESP.getMaxAllocHeap();
    
    if (freeHeap > 0) {
        float fragmentation = 1.0f - ((float)maxBlock / (float)freeHeap);
        int fragPercent = (int)(fragmentation * 100);
        
        LOG.printf("[MEMORY] %s - Fragmentation: %d%% (Free: %u, MaxBlock: %u)\n", 
                  context, fragPercent, freeHeap, maxBlock);
        
        if (fragmentation > 0.5) { // More than 50% fragmented
            LOG.printf("[MEMORY] %s - HIGH FRAGMENTATION DETECTED! Consider defragmentation\n", context);
            return; // Return true to indicate high fragmentation
        }
    }
}

// Function to get service pin color
inline uint32_t getServicePinColor(int type) {
    //LOG.printf("[LED] getServicePinColor %d\n", type);
    uint32_t color = 0;
    switch (type) {
        case POWER:
            color = DefaultColors::POWER;
            break;
        case WIFI:
            LOG.printf("[SERVICE LED] wifiConnected %d\n", wifi.isConnected());
            color = wifi.isConnected() ? DefaultColors::WIFI : DefaultColors::OFF;
            break;
        case DATA:
            LOG.printf("[SERVICE LED] websocketConnected %d\n", websocketConnected);
            color = websocketConnected ? DefaultColors::DATA : DefaultColors::OFF;
            break;
        case API:
            LOG.printf("[SERVICE LED] apiClients %d\n", api.getClientsCount());
            color = api.getClientsCount() > 0 ? DefaultColors::API : DefaultColors::OFF;
            break;
        case UPD_AVAILABLE:
            LOG.printf("[SERVICE LED] fwUpdateAvailable %d\n", fwUpdate.isUpdateAvailable());
            color = fwUpdate.isUpdateAvailable() ? DefaultColors::UPD_AVAILABLE : DefaultColors::OFF;
            break;
    }
    return color;
}

// Function to parse JSON payload and return JsonDocument
static JsonDocument parseJson(const char* payload) {
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, payload);
    if (error) {
        LOG.printf("[ERROR] Deserialization error: %s\n", error.f_str());
        return doc;
    } else {
        return doc;
    }
}


extern JaamSound sound;

// Function to get system information as JSON string for web interface
inline String getSystemInfoJson() {
    // Get system information
    size_t freeHeap = ESP.getFreeHeap();
    size_t totalHeap = ESP.getHeapSize();
    size_t usedHeap = totalHeap - freeHeap;
    size_t maxBlock = ESP.getMaxAllocHeap();
    float cpuTemp = roundToDecimal(temperatureRead(), 0);
    uint32_t uptime = millis() / 1000; // uptime in seconds
    
    // WiFi information
    int32_t wifiRSSI = WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0;
    
    // Websocket information - access via extern variable
    bool websocketAvailable = false;
    uint32_t websocketUptime = 0;
    
    if (lastWebsocketConnectTime > 0) {
        websocketUptime = (millis() - lastWebsocketConnectTime) / 1000; // in seconds
        websocketAvailable = true;
    }
    
    // WiFi uptime metric (in seconds)
    uint32_t wifiUptime = wifi.isConnected() ? (millis() - wifi.getConnectTime()) / 1000 : 0;

    JsonDocument doc;

    // models describe compact list fields
    JsonObject models = doc["system_models"].to<JsonObject>();
    {
        JsonArray mText = models["text"].to<JsonArray>();
        // [key, label, iconSvg, value]
        mText.add("key"); mText.add("label"); mText.add("iconSvg"); mText.add("value");
        JsonArray mBar = models["bar"].to<JsonArray>();
        // [key, label, unit, iconSvg, used, total]
        mBar.add("key"); mBar.add("label"); mBar.add("unit"); mBar.add("iconSvg"); mBar.add("used"); mBar.add("total");
        JsonArray mNum = models["number"].to<JsonArray>();
        // [key, label, unit, iconSvg, value]
        mNum.add("key"); mNum.add("label"); mNum.add("unit"); mNum.add("iconSvg"); mNum.add("value");
        JsonArray mTime = models["time"].to<JsonArray>();
        // [key, label, iconSvg, seconds]
        mTime.add("key"); mTime.add("label"); mTime.add("iconSvg"); mTime.add("seconds");
    }

    JsonArray system = doc["system"].to<JsonArray>();
    JsonArray item;

    // Memory bar (values in KB)
    {    
        item = system.add<JsonArray>();
        item.add("bar");
        item.add("memory");
        item.add("Пам'ять");
        item.add("KB");
        item.add(ICON_MEMORY);
        item.add((int)(usedHeap / 1024));
        item.add((int)(totalHeap / 1024));
    }

    // CPU temperature (number)
    {    
        item = system.add<JsonArray>();
        item.add("number");
        item.add("cpuTemp");
        item.add("Процесор");
        item.add("°C");
        item.add(ICON_CPU);
        item.add(cpuTemp);
    }

        // Firmware version (text)
    {    
        item = system.add<JsonArray>();
        item.add("text");
        item.add("version");
        item.add("Версія");
        item.add(ICON_VERSION);
        item.add(fwUpdate.getCurrentVersion());
    }

    // Uptime (time)
    {    
        item = system.add<JsonArray>();
        item.add("time");
        item.add("uptime");
        item.add("Час роботи");
        item.add(ICON_CLOCK);
        item.add(uptime);
    }

    // WiFi RSSI (number)
    {    
        item = system.add<JsonArray>();
        item.add("number");
        item.add("wifiSignal");
        item.add("WiFi");
        item.add("dBm");
        item.add(ICON_WIFI);
        item.add(wifiRSSI);
    }

    // WiFi uptime (time)
    {    
        item = system.add<JsonArray>();
        item.add("time");
        item.add("wifiUptime");
        item.add("WiFi uptime");
        item.add(ICON_CLOCK);
        item.add(wifiUptime);
    }

    // Websocket uptime (time)
    {    
        item = system.add<JsonArray>();
        item.add("time");
        item.add("websocketUptime");
        item.add("Websocket");
        item.add(ICON_WS);
        item.add(websocketUptime);
    }

    // Battery voltage if available (> 0)
    {    
        if (battery.isEnabled()) {
            item = system.add<JsonArray>();
            item.add("number");
            item.add("batteryVoltage");
            item.add("Батарея");
            item.add("V");
            item.add(ICON_BATTERY);
            item.add(roundToDecimal(battery.readVoltage(), 2));
        }
    }

    // Climate sensor data (only if any sensor is available)
    {    
        if (climate.isTemperatureAvailable()) {
            item = system.add<JsonArray>();
            item.add("number");
            item.add("localTemp");
            item.add("Температура");
            item.add("°C");
            item.add(ICON_TEMPERATURE);
            item.add(roundToDecimal(climate.getTemperature(), 0));
        }
    }
    {   
        if (climate.isHumidityAvailable()) {
            item = system.add<JsonArray>();
            item.add("number");
            item.add("localHumidity");
            item.add("Вологість");
            item.add("%");
            item.add(ICON_HUMIDITY);
            item.add(roundToDecimal(climate.getHumidity(), 0));
        }
    }
    {
        if (climate.isPressureAvailable()) {
            item = system.add<JsonArray>();
            item.add("number");
            item.add("localPressure");
            item.add("Тиск");
            item.add("mmHg");
            item.add(ICON_PRESSURE);
            item.add(roundToDecimal(climate.getPressure(), 0));
        }
    }

    // Light sensor data (only if available)
    {
        if (lightSensor.isAnySensorAvailable()) {
            item = system.add<JsonArray>();
            item.add("number");
            item.add("localLight");
            item.add("Освітленість");
            item.add("lx");
            item.add(ICON_LIGHT);
            item.add(roundToDecimal(lightSensor.getLightLevel(), 1));
        }
    }

    // API clients count (number)
    {
        item = system.add<JsonArray>();
        item.add("number");
        item.add("apiClients");
        item.add("API клієнтів");
        item.add("");
        item.add(ICON_USERS);
        item.add(api.isApiRunning() ? api.getClientsCount() : 0);
    }

    // DFPlayer status (тільки після реальної спроби ініціалізації, не просто "піни задані")
    {
        if (sound.isDFPlayerConnected() && sound.wasDFPlayerInitAttempted()) {
            item = system.add<JsonArray>();
            item.add("text");
            item.add("dfplayer");
            item.add("DF Player");
            item.add(ICON_DFPLAYER);
            if (sound.isDFPlayerEnabled()) {
                const char* backendName = sound.getDFBackend() == DFBackend::MINI ? "Mini" : "PRO";
                char buf[64];
                snprintf(buf, sizeof(buf), "Підключено (%s), %d треків", backendName, sound.dfTotalFiles);
                item.add(buf);
            } else {
                item.add("Не знайдено");
            }
        }
    }

    String response;
    serializeJson(doc, response);
    return response;
}

// Function to get alerts information as JSON string for web interface
inline String getAlertsJson() {
    JsonDocument doc;
    JsonArray regions = doc["regions"].to<JsonArray>();
    
    // Перебираємо всі регіони з alertsFlat (indexed by currentMap.meta position)
    for (size_t i = 0; i < currentMap.size; i++) {
        uint16_t flags16 = alertsFlat[i];
        uint16_t region_id = currentMap.meta[i].region_id;

        // Перевіряємо чи є активна повітряна тривога (high або low)
        bool airAlert = (flags16 & (1 << AlertModes::ALERT)) || (flags16 & (1 << AlertModes::ALERT_LOW));
        if (!airAlert) {
            continue; // Пропускаємо регіони без активної повітряної тривоги
        }

        // Перевіряємо чи регіон є в DISTRICTS
        bool foundInDistricts = false;
        String regionName = "";

        for (int j = 0; j < MAX_REGIONS; j++) {
            if (DISTRICTS[j].id == region_id) {
                foundInDistricts = true;
                regionName = DISTRICTS[j].name;
                break;
            }
        }

        if (!foundInDistricts) {
            continue; // Пропускаємо регіони не знайдені в DISTRICTS
        }
        
        // Створюємо об'єкт регіону
        JsonObject region = regions.add<JsonObject>();
        region["regionId"] = region_id;
        region["regionName"] = regionName;
        
        // Розкладаємо статуси тривог по бітам
        JsonObject alerts = region["alerts"].to<JsonObject>();
        alerts["air"] = (flags16 & (1 << AlertModes::ALERT)) ? 1 : 0;
        alerts["artillery"] = (flags16 & (1 << AlertModes::ARTILLERY)) ? 1 : 0;
        alerts["urban"] = (flags16 & (1 << AlertModes::URBAN)) ? 1 : 0;
        alerts["chemical"] = (flags16 & (1 << AlertModes::CHEMICAL)) ? 1 : 0;
        alerts["nuclear"] = (flags16 & (1 << AlertModes::NUCLEAR)) ? 1 : 0;
        alerts["drones"] = (flags16 & (1 << AlertModes::DRONES)) ? 1 : 0;
        alerts["missiles"] = (flags16 & (1 << AlertModes::MISSILES)) ? 1 : 0;
        alerts["kab"] = (flags16 & (1 << AlertModes::KABS)) ? 1 : 0;
        alerts["ballistic"] = (flags16 & (1 << AlertModes::BALLISTIC)) ? 1 : 0;
        alerts["explosion"] = (flags16 & (1 << AlertModes::EXPLOSION)) ? 1 : 0;
        alerts["recon"] = (flags16 & (1 << AlertModes::RECON_DRONES)) ? 1 : 0;
        alerts["air_low"] = (flags16 & (1 << AlertModes::ALERT_LOW)) ? 1 : 0;
    }
    
    String response;
    serializeJson(doc, response);
    return response;
}

inline const char* getNameById(const SettingListItem list[], int id, int size) {
  for (int i = 0; i < size; i++) {
    if (list[i].id == id) {
      return list[i].name;
    }
  }
  return "";
}

inline int getIndexById(const SettingListItem list[], int id, int size) {
  for (int i = 0; i < size; i++) {
    if (list[i].id == id) {
      return i;
    }
  }
  return 0;
}

inline bool saveMapMode(int newMapMode) {
  if (newMapMode == settings.getInt(MAP_MODE)) return false;

  if (newMapMode == 5) {
    prevMapMode = settings.getInt(MAP_MODE);
  }
  const char* mapModeName = getNameById(MAP_MODES, newMapMode, MAP_MODES_COUNT);
  display.showServiceMessage(mapModeName, "Режим мапи:");

  settings.saveInt(MAP_MODE, newMapMode);

  return true;
}

inline bool saveDisplayMode(int newDisplayMode) {
  if (newDisplayMode == settings.getInt(DISPLAY_MODE)) return false;

  const char* displayModeName = getNameById(DISPLAY_MODES, newDisplayMode, DISPLAY_MODES_COUNT);
  display.showServiceMessage(displayModeName, "Режим дисплею:");

  settings.saveInt(DISPLAY_MODE, newDisplayMode);
  
  return true;
}

inline void nextMapMode() {
  int newIndex = getIndexById(MAP_MODES, settings.getInt(MAP_MODE), MAP_MODES_COUNT);
  do {
    if (newIndex >= MAP_MODES_COUNT - 1) {
      newIndex = 0;
    } else {
      newIndex++;
    }
  } while (MAP_MODES[newIndex].ignore);

  saveMapMode(MAP_MODES[newIndex].id);
}

inline void nextDisplayMode() {
  int newIndex = getIndexById(DISPLAY_MODES, settings.getInt(DISPLAY_MODE), DISPLAY_MODES_COUNT);
  do {
    if (newIndex >= DISPLAY_MODES_COUNT - 1) {
      newIndex = 0;
    } else {
      newIndex++;
    }
  } while (DISPLAY_MODES[newIndex].ignore);

  saveDisplayMode(DISPLAY_MODES[newIndex].id);
}

inline int getCurrentPeriodIndex(int periodLength, int periodCount, long currentSeconds) {
  if (periodLength <= 0 || periodCount <= 0) {
    return 0;
  }
  return (currentSeconds / periodLength) % periodCount;
}

// Sentinel: немає даних температури для регіону (encoded −0; сервер шле +0 як 0x00)
static const uint8_t TEMP_NO_DATA = 0x80;

// Helper: decode encoded temperature byte (7 bits value, 1 bit sign: 0=+, 1=-)
static inline int decodeTemperature(uint8_t enc) {
    int magnitude = (int)(enc & 0x7F);
    bool negative = (enc & 0x80) != 0; // last bit is sign
    return negative ? -magnitude : magnitude;
}
