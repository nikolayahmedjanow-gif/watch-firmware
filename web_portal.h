#ifndef WEB_PORTAL_H
#define WEB_PORTAL_H

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include "config.h"
#include "ui_screens.h"

extern WebServer server;
extern DNSServer dnsServer;
extern bool isApModeActive;

static const char HTML_HEADER[] PROGMEM = 
"<!DOCTYPE html><html><head><meta charset='UTF-8'>"
"<meta name='viewport' content='width=device-width, initial-scale=1.0'>"
"<title>ESP32 AMOLED SmartWatch Setup</title>"
"<style>"
"body{background:#121212;color:#E0E0E0;font-family:system-ui,-apple-system,sans-serif;margin:0;padding:16px;}"
".c{max-width:480px;margin:0 auto;background:#1E1E1E;padding:24px;border-radius:16px;box-shadow:0 4px 20px rgba(0,0,0,0.5);}"
"h2,h3{color:#00E5FF;margin-top:0;}"
"label{display:block;margin:12px 0 4px;font-size:14px;color:#B0B0B0;}"
"input,select,textarea{width:100%;padding:10px;border-radius:8px;border:1px solid #333;background:#2A2A2A;color:#FFF;box-sizing:border-box;font-size:14px;}"
"input[type=range]{accent-color:#00E5FF;padding:0;}"
"button{background:#00E5FF;color:#000;border:none;padding:12px;font-weight:bold;width:100%;border-radius:8px;margin-top:16px;cursor:pointer;font-size:15px;}"
"button.del{background:#FF3D00;color:#FFF;padding:6px 12px;width:auto;margin:0;}"
".net-item{display:flex;justify-content:space-between;align-items:center;padding:10px;background:#252525;border-radius:8px;margin-bottom:8px;}"
".footer{text-align:center;margin-top:24px;font-size:12px;color:#777;}"
"</style></head><body><div class='c'>";

inline void handleRoot() {
    String html = FPSTR(HTML_HEADER);
    html += "<h2>Настройки Часов AMOLED</h2>";

    // Блок Wi-Fi
    html += "<h3>Wi-Fi Подключения</h3>";
    html += "<form method='POST' action='/save_wifi'>";
    html += "<label>Имя сети (SSID):</label><input type='text' name='ssid' required>";
    html += "<label>Пароль:</label><input type='password' name='pass'>";
    html += "<button type='submit'>Добавить сеть Wi-Fi</button></form>";

    html += "<h4 style='margin-top:20px;'>Сохраненные сети:</h4>";
    if (sysCfg.wifi_count == 0) {
        html += "<p style='color:#777;'>Нет сохраненных сетей</p>";
    } else {
        for (uint8_t i = 0; i < sysCfg.wifi_count; i++) {
            html += "<div class='net-item'><span>" + String(sysCfg.wifi_ssid[i]) + "</span>";
            html += "<form method='POST' action='/del_wifi' style='margin:0;'>";
            html += "<input type='hidden' name='idx' value='" + String(i) + "'>";
            html += "<button type='submit' class='del'>Удалить</button></form></div>";
        }
    }

    // Блок Google Gemini AI
    html += "<h3 style='margin-top:28px;'>Голосовой ИИ (Google Gemini)</h3>";
    html += "<form method='POST' action='/save_ai'>";
    html += "<label>Gemini API Key:</label><input type='password' name='api_key' value='" + String(sysCfg.gemini_api_key) + "'>";
    html += "<label>Модель:</label><input type='text' name='model' value='" + String(sysCfg.gemini_model) + "'>";
    html += "<label>Системный промпт:</label><textarea rows='3' name='prompt'>" + String(sysCfg.system_prompt) + "</textarea>";
    html += "<button type='submit'>Сохранить параметры ИИ</button></form>";

    // Блок параметров экрана и звука
    html += "<h3 style='margin-top:28px;'>Системные параметры</h3>";
    html += "<form method='POST' action='/save_settings'>";
    html += "<label>Яркость AMOLED (" + String(sysCfg.brightness) + "%):</label>";
    html += "<input type='range' min='5' max='100' name='brightness' value='" + String(sysCfg.brightness) + "'>";
    html += "<label>Громкость ES8311 (" + String(sysCfg.volume) + "%):</label>";
    html += "<input type='range' min='0' max='100' name='volume' value='" + String(sysCfg.volume) + "'>";
    html += "<label>Таймаут Always-On Display (AOD):</label><select name='aod_timeout'>";
    html += "<option value='15'" + String(sysCfg.aod_timeout_sec == 15 ? " selected" : "") + ">15 секунд</option>";
    html += "<option value='30'" + String(sysCfg.aod_timeout_sec == 30 ? " selected" : "") + ">30 секунд</option>";
    html += "<option value='60'" + String(sysCfg.aod_timeout_sec == 60 ? " selected" : "") + ">60 секунд</option>";
    html += "<option value='0'" + String(sysCfg.aod_timeout_sec == 0 ? " selected" : "") + ">Выключено (Всегда включен)</option></select>";
    html += "<button type='submit'>Применить параметры</button></form>";

    // Перезагрузка
    html += "<form method='POST' action='/reboot' style='margin-top:20px;'>";
    html += "<button type='submit' style='background:#FF9100;'>Перезагрузить часы</button></form>";

    html += "<div class='footer'>ESP32-S3-Touch-AMOLED-2.06 | GMT+5</div></div></body></html>";
    server.send(200, "text/html", html);
}

inline void handleSaveWifi() {
    String ssid = server.arg("ssid");
    String pass = server.arg("pass");
    if (ssid.length() > 0) {
        addWifiCredential(ssid.c_str(), pass.c_str());
    }
    server.sendHeader("Location", "/");
    server.send(303);
}

inline void handleDeleteWifi() {
    int idx = server.arg("idx").toInt();
    removeWifiCredential(idx);
    server.sendHeader("Location", "/");
    server.send(303);
}

inline void handleSaveAi() {
    if (server.hasArg("api_key")) snprintf(sysCfg.gemini_api_key, sizeof(sysCfg.gemini_api_key), "%s", server.arg("api_key").c_str());
    if (server.hasArg("model")) snprintf(sysCfg.gemini_model, sizeof(sysCfg.gemini_model), "%s", server.arg("model").c_str());
    if (server.hasArg("prompt")) snprintf(sysCfg.system_prompt, sizeof(sysCfg.system_prompt), "%s", server.arg("prompt").c_str());
    saveConfiguration();
    server.sendHeader("Location", "/");
    server.send(303);
}

inline void handleSaveSettings() {
    if (server.hasArg("brightness")) {
        sysCfg.brightness = server.arg("brightness").toInt();
        setAmoledBrightness(sysCfg.brightness);
    }
    if (server.hasArg("volume")) sysCfg.volume = server.arg("volume").toInt();
    if (server.hasArg("aod_timeout")) sysCfg.aod_timeout_sec = server.arg("aod_timeout").toInt();
    saveConfiguration();
    server.sendHeader("Location", "/");
    server.send(303);
}

inline void handleReboot() {
    server.send(200, "text/html", "<h2>Часы перезагружаются...</h2>");
    delay(500);
    ESP.restart();
}

inline void startCaptivePortal() {
    WiFi.disconnect();
    WiFi.mode(WIFI_AP);
    WiFi.softAP("Watch-Setup", "");
    IPAddress apIP(192, 168, 4, 1);
    WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));

    dnsServer.start(53, "*", apIP);

    server.on("/", handleRoot);
    server.on("/save_wifi", HTTP_POST, handleSaveWifi);
    server.on("/del_wifi", HTTP_POST, handleDeleteWifi);
    server.on("/save_ai", HTTP_POST, handleSaveAi);
    server.on("/save_settings", HTTP_POST, handleSaveSettings);
    server.on("/reboot", HTTP_POST, handleReboot);

    // Captive Portal перенаправления для мобильных платформ
    server.on("/generate_204", handleRoot);
    server.on("/gen_204", handleRoot);
    server.on("/hotspot-detect.html", handleRoot);
    server.onNotFound(handleRoot);

    server.begin();
    isApModeActive = true;
}

inline void startLocalWebServer() {
    if (!MDNS.begin("watch")) {
        // Ошибка mDNS
    } else {
        MDNS.addService("http", "tcp", 80);
    }

    server.on("/", handleRoot);
    server.on("/save_wifi", HTTP_POST, handleSaveWifi);
    server.on("/del_wifi", HTTP_POST, handleDeleteWifi);
    server.on("/save_ai", HTTP_POST, handleSaveAi);
    server.on("/save_settings", HTTP_POST, handleSaveSettings);
    server.on("/reboot", HTTP_POST, handleReboot);
    server.begin();
}

#endif // WEB_PORTAL_H