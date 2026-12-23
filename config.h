#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include <Preferences.h>

// ======================== ПИНЫ ДИСПЛЕЯ (CO5300 QSPI) ========================
#define LCD_CS       12
#define LCD_SCLK     11
#define LCD_SDIO0    4
#define LCD_SDIO1    5
#define LCD_SDIO2    6
#define LCD_SDIO3    7
#define LCD_RESET    8
#define LCD_WIDTH    410
#define LCD_HEIGHT   502

// ======================== СИСТЕМНАЯ ШИНА I2C ================================
#define I2C_SDA_PIN  15
#define I2C_SCL_PIN  14

// ======================== СЕНСОРНЫЙ ЭКРАН (FT3168) ==========================
#define TP_INT_PIN   38
#define TP_RST_PIN   9
#define TP_I2C_ADDR  0x38

// ======================== АУДИО (ES8311 & I2S) ==============================
#define I2S_MCLK_PIN 16
#define I2S_BCLK_PIN 41
#define I2S_LRCK_PIN 45
#define I2S_DOUT_PIN 40
#define I2S_DIN_PIN  42
#define PA_CTRL_PIN  46
#define ES8311_ADDR  0x18
#define ES7210_ADDR  0x40

// ======================== ДАТЧИКИ И КНОПКИ ==================================
#define IMU_INT_PIN  21
#define IMU_I2C_ADDR 0x6B
#define RTC_INT_PIN  39
#define RTC_I2C_ADDR 0x51
#define BTN_BOOT_PIN 0
#define BTN_PWR_PIN  10

// ======================== НАСТРОЙКИ СЕТИ И ХРАНИЛИЩА ========================
#define MAX_WIFI_NETWORKS 5
#define PREFS_NAMESPACE   "watch_cfg"

struct SystemConfig {
    char gemini_api_key[96];
    char gemini_model[32];
    char system_prompt[256];
    int32_t timezone_offset_sec;
    uint8_t brightness;        // 0 - 100 %
    uint8_t volume;            // 0 - 100 %
    uint16_t aod_timeout_sec;  // 15, 30, 60, 0 = Выкл
    char wifi_ssid[MAX_WIFI_NETWORKS][33];
    char wifi_pass[MAX_WIFI_NETWORKS][65];
    uint8_t wifi_count;
};

extern SystemConfig sysCfg;
extern Preferences prefs;

inline void loadDefaultConfig() {
    snprintf(sysCfg.gemini_api_key, sizeof(sysCfg.gemini_api_key), "%s", "");
    snprintf(sysCfg.gemini_model, sizeof(sysCfg.gemini_model), "%s", "gemini-3.8-flash");
    snprintf(sysCfg.system_prompt, sizeof(sysCfg.system_prompt), "%s", "Отвечай кратко на русском языке без спецсимволов и смайликов");
    sysCfg.timezone_offset_sec = 18000; // GMT+5 (Asia/Ashgabat)
    sysCfg.brightness = 80;
    sysCfg.volume = 85;
    sysCfg.aod_timeout_sec = 15;
    sysCfg.wifi_count = 0;
    memset(sysCfg.wifi_ssid, 0, sizeof(sysCfg.wifi_ssid));
    memset(sysCfg.wifi_pass, 0, sizeof(sysCfg.wifi_pass));
}

inline void initConfiguration() {
    prefs.begin(PREFS_NAMESPACE, false);
    if (!prefs.isKey("initialized")) {
        loadDefaultConfig();
        prefs.putBool("initialized", true);
        prefs.putString("gemini_key", sysCfg.gemini_api_key);
        prefs.putString("gemini_model", sysCfg.gemini_model);
        prefs.putString("sys_prompt", sysCfg.system_prompt);
        prefs.putInt("tz_offset", sysCfg.timezone_offset_sec);
        prefs.putUChar("brightness", sysCfg.brightness);
        prefs.putUChar("volume", sysCfg.volume);
        prefs.putUShort("aod_timeout", sysCfg.aod_timeout_sec);
        prefs.putUChar("wifi_count", sysCfg.wifi_count);
    } else {
        String key = prefs.getString("gemini_key", "");
        snprintf(sysCfg.gemini_api_key, sizeof(sysCfg.gemini_api_key), "%s", key.c_str());
        String model = prefs.getString("gemini_model", "gemini-3.8-flash");
        snprintf(sysCfg.gemini_model, sizeof(sysCfg.gemini_model), "%s", model.c_str());
        String prompt = prefs.getString("sys_prompt", "Отвечай кратко на русском языке без спецсимволов и смайликов");
        snprintf(sysCfg.system_prompt, sizeof(sysCfg.system_prompt), "%s", prompt.c_str());
        sysCfg.timezone_offset_sec = prefs.getInt("tz_offset", 18000);
        sysCfg.brightness = prefs.getUChar("brightness", 80);
        sysCfg.volume = prefs.getUChar("volume", 85);
        sysCfg.aod_timeout_sec = prefs.getUShort("aod_timeout", 15);
        sysCfg.wifi_count = prefs.getUChar("wifi_count", 0);
        if (sysCfg.wifi_count > MAX_WIFI_NETWORKS) sysCfg.wifi_count = MAX_WIFI_NETWORKS;

        for (uint8_t i = 0; i < sysCfg.wifi_count; i++) {
            char kSsid[16], kPass[16];
            snprintf(kSsid, sizeof(kSsid), "ssid_%d", i);
            snprintf(kPass, sizeof(kPass), "pass_%d", i);
            String s = prefs.getString(kSsid, "");
            String p = prefs.getString(kPass, "");
            snprintf(sysCfg.wifi_ssid[i], sizeof(sysCfg.wifi_ssid[i]), "%s", s.c_str());
            snprintf(sysCfg.wifi_pass[i], sizeof(sysCfg.wifi_pass[i]), "%s", p.c_str());
        }
    }
}

inline void saveConfiguration() {
    prefs.putString("gemini_key", sysCfg.gemini_api_key);
    prefs.putString("gemini_model", sysCfg.gemini_model);
    prefs.putString("sys_prompt", sysCfg.system_prompt);
    prefs.putInt("tz_offset", sysCfg.timezone_offset_sec);
    prefs.putUChar("brightness", sysCfg.brightness);
    prefs.putUChar("volume", sysCfg.volume);
    prefs.putUShort("aod_timeout", sysCfg.aod_timeout_sec);
    prefs.putUChar("wifi_count", sysCfg.wifi_count);

    for (uint8_t i = 0; i < sysCfg.wifi_count; i++) {
        char kSsid[16], kPass[16];
        snprintf(kSsid, sizeof(kSsid), "ssid_%d", i);
        snprintf(kPass, sizeof(kPass), "pass_%d", i);
        prefs.putString(kSsid, sysCfg.wifi_ssid[i]);
        prefs.putString(kPass, sysCfg.wifi_pass[i]);
    }
}

inline bool addWifiCredential(const char* ssid, const char* pass) {
    if (ssid == nullptr || strlen(ssid) == 0) return false;
    for (uint8_t i = 0; i < sysCfg.wifi_count; i++) {
        if (strcmp(sysCfg.wifi_ssid[i], ssid) == 0) {
            snprintf(sysCfg.wifi_pass[i], sizeof(sysCfg.wifi_pass[i]), "%s", pass ? pass : "");
            saveConfiguration();
            return true;
        }
    }
    if (sysCfg.wifi_count < MAX_WIFI_NETWORKS) {
        snprintf(sysCfg.wifi_ssid[sysCfg.wifi_count], sizeof(sysCfg.wifi_ssid[sysCfg.wifi_count]), "%s", ssid);
        snprintf(sysCfg.wifi_pass[sysCfg.wifi_count], sizeof(sysCfg.wifi_pass[sysCfg.wifi_count]), "%s", pass ? pass : "");
        sysCfg.wifi_count++;
        saveConfiguration();
        return true;
    }
    return false;
}

inline bool removeWifiCredential(uint8_t index) {
    if (index >= sysCfg.wifi_count) return false;
    for (uint8_t i = index; i < sysCfg.wifi_count - 1; i++) {
        memcpy(sysCfg.wifi_ssid[i], sysCfg.wifi_ssid[i + 1], sizeof(sysCfg.wifi_ssid[i]));
        memcpy(sysCfg.wifi_pass[i], sysCfg.wifi_pass[i + 1], sizeof(sysCfg.wifi_pass[i]));
    }
    sysCfg.wifi_count--;
    saveConfiguration();
    return true;
}

#endif // CONFIG_H