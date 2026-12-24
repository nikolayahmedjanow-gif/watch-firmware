#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiMulti.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <time.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#define XPOWERS_CHIP_AXP2101
#include "XPowersLib.h"
#include <SensorQMI8658.hpp>

#include "config.h"
#include "ui_screens.h"
#include "web_portal.h"
#include "audio_ai.h"

// ======================== ГЛОБАЛЬНЫЕ ОБЪЕКТЫ ================================
SystemConfig sysCfg;
Preferences prefs;
WiFiMulti wifiMulti;
WebServer server(80);
DNSServer dnsServer;
Audio audioPlayer;
XPowersPMU pmu;
SensorQMI8658 qmi;

Arduino_DataBus *bus = nullptr;
Arduino_GFX *gfx = nullptr;

ScreenState currentScreen = SCREEN_MAIN;
NotificationData currentNotification = {"", "", false, false};
bool isRecordingAudio = false;
bool isAiThinking = false;
bool isAiSpeaking = false;
char aiResponseText[1024] = {0};
int16_t aiScrollOffsetY = 0;

uint8_t* pcmRecordBuffer = nullptr;
size_t recordedAudioBytes = 0;
bool isApModeActive = false;

// Таймеры
unsigned long lastActivityTime = 0;
unsigned long lastClockUpdate = 0;
unsigned long recordStartTime = 0;

// BLE Chronos UUIDs
#define CHRONOS_SERVICE_UUID        "00001802-0000-1000-8000-00805F9B34FB"
#define CHRONOS_NOTIF_CHAR_UUID     "00002A46-0000-1000-8000-00805F9B34FB"
#define CTS_SERVICE_UUID            "00001805-0000-1000-8000-00805F9B34FB"
#define CTS_TIME_CHAR_UUID          "00002A2B-0000-1000-8000-00805F9B34FB"

static bool bleClientConnected = false;
BLEServer* pBleServer = nullptr;
BLECharacteristic* pNotifCharacteristic = nullptr;

// ==================== BLE ОБРАБОТЧИКИ СООБЩЕНИЙ CHRONOS ====================
class BleServerCallbacks : public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) override {
        bleClientConnected = true;
    }
    void onDisconnect(BLEServer* pServer) override {
        bleClientConnected = false;
        pServer->startAdvertising();
    }
};

class ChronosNotificationCallback : public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic* pChar) override {
        String rxData = pChar->getValue().c_str();
        if (rxData.length() > 0) {
            currentNotification.active = true;
            lastActivityTime = millis();

            // Проверка флага звонка
            if (rxData.startsWith("CALL:")) {
                currentNotification.is_call = true;
                snprintf(currentNotification.title, sizeof(currentNotification.title), "Вызов");
                snprintf(currentNotification.message, sizeof(currentNotification.message), "%s", rxData.substring(5).c_str());
            } else {
                currentNotification.is_call = false;
                int sep = rxData.indexOf('|');
                if (sep != -1) {
                    snprintf(currentNotification.title, sizeof(currentNotification.title), "%s", rxData.substring(0, sep).c_str());
                    snprintf(currentNotification.message, sizeof(currentNotification.message), "%s", rxData.substring(sep + 1).c_str());
                } else {
                    snprintf(currentNotification.title, sizeof(currentNotification.title), "Уведомление");
                    snprintf(currentNotification.message, sizeof(currentNotification.message), "%s", rxData.c_str());
                }
            }

            if (currentScreen == SCREEN_AOD) {
                setAmoledBrightness(sysCfg.brightness);
            }
            currentScreen = SCREEN_NOTIFICATION;
            drawNotificationCard(currentNotification);
        }
    }
};

class CtsTimeCallback : public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic* pChar) override {
        String val = pChar->getValue().c_str();
        if (val.length() >= 7) {
            struct tm t;
            t.tm_year = (uint8_t)val[0] | ((uint8_t)val[1] << 8) - 1900;
            t.tm_mon  = val[2] - 1;
            t.tm_mday = val[3];
            t.tm_hour = val[4];
            t.tm_min  = val[5];
            t.tm_sec  = val[6];
            time_t epoch = mktime(&t);
            struct timeval tv = { .tv_sec = epoch, .tv_usec = 0 };
            settimeofday(&tv, NULL);
        }
    }
};

inline void initChronosBle() {
    BLEDevice::init("Watch-AMOLED");
    pBleServer = BLEDevice::createServer();
    pBleServer->setCallbacks(new BleServerCallbacks());

    // Сервис уведомлений
    BLEService* pNotifService = pBleServer->createService(CHRONOS_SERVICE_UUID);
    pNotifCharacteristic = pNotifService->createCharacteristic(
        CHRONOS_NOTIF_CHAR_UUID,
        BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_NOTIFY
    );
    pNotifCharacteristic->setCallbacks(new ChronosNotificationCallback());
    pNotifCharacteristic->addDescriptor(new BLE2902());
    pNotifService->start();

    // Сервис времени CTS
    BLEService* pCtsService = pBleServer->createService(CTS_SERVICE_UUID);
    BLECharacteristic* pCtsChar = pCtsService->createCharacteristic(
        CTS_TIME_CHAR_UUID,
        BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_READ
    );
    pCtsChar->setCallbacks(new CtsTimeCallback());
    pCtsService->start();

    BLEAdvertising* pAdv = BLEDevice::getAdvertising();
    pAdv->addServiceUUID(CHRONOS_SERVICE_UUID);
    pAdv->addServiceUUID(CTS_SERVICE_UUID);
    pAdv->setScanResponse(true);
    BLEDevice::startAdvertising();
}

// ==================== ИНИЦИАЛИЗАЦИЯ PMU И ДАТЧИКОВ ====================
inline void initPowerManagement() {
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    if (pmu.begin(Wire, AXP2101_SLAVE_ADDRESS, I2C_SDA_PIN, I2C_SCL_PIN)) {
		pmu.setDC1Voltage(3300);
   	    pmu.enableDC1();
        pmu.setALDO1Voltage(3300); // Питание периферии
        pmu.enableALDO1();
        pmu.setALDO2Voltage(3300); // Питание панели AMOLED
        pmu.enableALDO2();
        pmu.setALDO3Voltage(3300);
        pmu.enableALDO3();
        pmu.setALDO4Voltage(3300);
        pmu.enableALDO4();
        pmu.enableBattDetection();
        pmu.enableBattVoltageMeasure();
    }
}

inline void initImuSensor() {
    if (qmi.begin(Wire, IMU_I2C_ADDR, I2C_SDA_PIN, I2C_SCL_PIN)) {
        qmi.configAccelerometer(SensorQMI8658::ACC_RANGE_4G, SensorQMI8658::ACC_ODR_125Hz);
		qmi.configGyroscope(SensorQMI8658::GYR_RANGE_512DPS, SensorQMI8658::GYR_ODR_112_1Hz);
        qmi.enableAccelerometer();
        qmi.enableGyroscope();
    }
}

inline bool checkWristTiltWake() {
    float ax = 0, ay = 0, az = 0;
    if (qmi.getDataReady()) {
        qmi.getAccelerometer(ax, ay, az);
        // Определение резкого поворота кисти на себя
        if (ay > 0.65 && az > 0.20) {
            return true;
        }
    }
    return false;
}

// ==================== СЕТЬ WI-FI И СИНХРОНИЗАЦИЯ NTP ====================
inline void syncNtpTime() {
    configTime(sysCfg.timezone_offset_sec, 0, "pool.ntp.org", "time.nist.gov");
}

inline void setupNetworkConnections() {
    WiFi.mode(WIFI_STA);
    for (uint8_t i = 0; i < sysCfg.wifi_count; i++) {
        wifiMulti.addAP(sysCfg.wifi_ssid[i], sysCfg.wifi_pass[i]);
    }

    // Если есть сети, пытаемся подключиться 15 секунд
    if (sysCfg.wifi_count > 0) {
        unsigned long startAttempt = millis();
        while (wifiMulti.run() != WL_CONNECTED && millis() - startAttempt < 15000) {
            delay(200);
        }
    }

    if (WiFi.status() == WL_CONNECTED) {
        syncNtpTime();
        startLocalWebServer();
    } else {
        // Таймаут истек или сетей нет — запуск точки доступа с Captive Portal
        startCaptivePortal();
    }
}

// ==================== ТОЧКА ВХОДА SETUP ====================================
void setup() {

  Serial.begin(115200);
  delay(500);
  Serial.println("START_OK");

  initConfiguration();
  Serial.println("1_CFG_OK");

  initPowerManagement();
  Serial.println("2_PMU_OK");

  initDisplayHardware();
  Serial.println("3_DISP_OK");

  initEs8311Codec();
  Serial.println("4_AUDIO_OK");

  initChronosBle();
  Serial.println("5_BLE_OK");

  setupNetworkConnections();
  Serial.println("6_WIFI_OK");


    // Выделение буфера аудиозаписи в PSRAM
    pcmRecordBuffer = (uint8_t*)ps_malloc(AUDIO_BUFFER_SIZE);
    if (!pcmRecordBuffer) {
        pcmRecordBuffer = (uint8_t*)malloc(32000); // Аварийный буфер в SRAM
    }

    setupNetworkConnections();

    lastActivityTime = millis();
	Serial.println("SETUP_DONE");

}

// ==================== ОСНОВНОЙ ЦИКЛ LOOP ===================================
void loop() {
    unsigned long currentMillis = millis();

    // 1. Обслуживание DNS и Web-сервера
    if (isApModeActive) {
        dnsServer.processNextRequest();
    }
    server.handleClient();

    // 2. Аудиопоток при озвучивании TTS
    if (isAiSpeaking && audioPlayer.isRunning()) {
        audioPlayer.loop();
    }

    // 3. Контроль таймаута перехода в режим Always-On Display (AOD)
    if (sysCfg.aod_timeout_sec > 0 && currentScreen != SCREEN_AOD && !isRecordingAudio && !isAiSpeaking) {
        if (currentMillis - lastActivityTime > (unsigned long)(sysCfg.aod_timeout_sec * 1000)) {
            currentScreen = SCREEN_AOD;
            setAmoledBrightness(5); // Минимальная яркость для AOD
            gfx->fillScreen(C_BLACK);
        }
    }

    // 4. Пробуждение по взмаху запястья (акселерометр QMI8658)
    if (currentScreen == SCREEN_AOD) {
        if (checkWristTiltWake()) {
            currentScreen = SCREEN_MAIN;
            setAmoledBrightness(sysCfg.brightness);
            gfx->fillScreen(C_BLACK);
            lastActivityTime = currentMillis;
        }
    }

    // 5. Обработка сенсорного экрана FT3168
    TouchPoint tp = readTouchData();
    if (tp.touched) {
        lastActivityTime = currentMillis;

        // Если экран был в AOD — пробуждаем по первому тапу
        if (currentScreen == SCREEN_AOD) {
            currentScreen = SCREEN_MAIN;
            setAmoledBrightness(sysCfg.brightness);
            gfx->fillScreen(C_BLACK);
            delay(150);
            return;
        }

        // Экран уведомлений: закрытие по тапу
        if (currentScreen == SCREEN_NOTIFICATION) {
            currentNotification.active = false;
            currentScreen = SCREEN_MAIN;
            gfx->fillScreen(C_BLACK);
            delay(150);
            return;
        }

        // Главный экран: обработка нажатий
        if (currentScreen == SCREEN_MAIN) {
            // Кнопка микрофона внизу
            int dx = tp.x - (LCD_WIDTH / 2);
            int dy = tp.y - 380;
            if ((dx * dx + dy * dy) <= (55 * 55)) {
                if (!isRecordingAudio) {
                    // Старт записи
                    isRecordingAudio = true;
                    recordedAudioBytes = 0;
                    setupI2sMicRecord();
                    recordStartTime = currentMillis;
		    time_t nowRec = time(nullptr);
                    drawMainClockScreen(localtime(&nowRec), pmu.getBatteryPercent(), pmu.isCharging(), WiFi.status() == WL_CONNECTED, bleClientConnected);

                } else {
                    // Остановка записи и запуск запроса в Gemini
                    isRecordingAudio = false;
                    i2s_driver_uninstall(I2S_NUM_0);
                    queryGeminiVoiceAssistant();
                }
                delay(200);
                return;
            }

            // Свайп сверху вниз: вход в настройки
            if (tp.y < 80) {
                currentScreen = SCREEN_SETTINGS;
                drawSettingsScreen(WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "Точка AP: 192.168.4.1");
                delay(200);
                return;
            }
        }

        // Экран настроек: регулировка слайдеров и кнопок
        if (currentScreen == SCREEN_SETTINGS) {
            // Слайдер яркости
            if (tp.y >= 95 && tp.y <= 145 && tp.x >= 30 && tp.x <= 380) {
                sysCfg.brightness = constrain((tp.x - 30) * 100 / 350, 5, 100);
                setAmoledBrightness(sysCfg.brightness);
                saveConfiguration();
                drawSettingsScreen(WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "192.168.4.1");
                delay(50);
            }
            // Слайдер громкости
            else if (tp.y >= 175 && tp.y <= 225 && tp.x >= 30 && tp.x <= 380) {
                sysCfg.volume = constrain((tp.x - 30) * 100 / 350, 0, 100);
                saveConfiguration();
                drawSettingsScreen(WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "192.168.4.1");
                delay(50);
            }
            // Кнопки таймаута AOD
            else if (tp.y >= 265 && tp.y <= 305) {
                if (tp.x >= 30 && tp.x < 118) sysCfg.aod_timeout_sec = 15;
                else if (tp.x >= 118 && tp.x < 206) sysCfg.aod_timeout_sec = 30;
                else if (tp.x >= 206 && tp.x < 294) sysCfg.aod_timeout_sec = 60;
                else if (tp.x >= 294 && tp.x <= 382) sysCfg.aod_timeout_sec = 0;
                saveConfiguration();
                drawSettingsScreen(WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "192.168.4.1");
                delay(150);
            }
            // Кнопка включения режима точки доступа
            else if (tp.y >= 335 && tp.y <= 385 && tp.x >= 30 && tp.x <= 380) {
                startCaptivePortal();
                drawSettingsScreen("192.168.4.1 (Watch-Setup)");
                delay(300);
            }
            // Свайп вверх или нажатие снизу: возврат на главный экран
            else if (tp.y > 430) {
                currentScreen = SCREEN_MAIN;
                gfx->fillScreen(C_BLACK);
                delay(150);
            }
        }

        // Экран чата ИИ
        if (currentScreen == SCREEN_AI_CHAT) {
            // Кнопка назад
            if (tp.y >= 430 && tp.x >= 120 && tp.x <= 290) {
                if (audioPlayer.isRunning()) audioPlayer.stopSong();
                enableAudioAmplifier(false);
                isAiSpeaking = false;
                currentScreen = SCREEN_MAIN;
                gfx->fillScreen(C_BLACK);
                delay(150);
            }
            // Прокрутка свайпом вверх/вниз
            else if (tp.y > 80 && tp.y < 420) {
                if (tp.y < 200) aiScrollOffsetY = constrain(aiScrollOffsetY + 30, -300, 0);
                else aiScrollOffsetY = constrain(aiScrollOffsetY - 30, -300, 0);
                drawAiChatScreen();
                delay(100);
            }
        }
    }

    // 6. Считывание данных с микрофона в буфер PSRAM во время записи
    if (isRecordingAudio) {
        size_t bytesRead = 0;
        uint8_t tempBuf[512];
        i2s_read(I2S_NUM_0, tempBuf, sizeof(tempBuf), &bytesRead, portMAX_DELAY);

        if (bytesRead > 0 && (recordedAudioBytes + bytesRead) < (AUDIO_BUFFER_SIZE - WAV_HEADER_SIZE)) {
            memcpy(pcmRecordBuffer + WAV_HEADER_SIZE + recordedAudioBytes, tempBuf, bytesRead);
            recordedAudioBytes += bytesRead;
        }

        // Автоматическая остановка по таймауту 10 сек
        if (currentMillis - recordStartTime >= (RECORD_TIME_SECONDS * 1000)) {
            isRecordingAudio = false;
            i2s_driver_uninstall(I2S_NUM_0);
            queryGeminiVoiceAssistant();
        }
    }

    // 7. Обновление экранов по таймеру 1 секунды
    if (currentMillis - lastClockUpdate >= 1000) {
        lastClockUpdate = currentMillis;

        time_t now = time(nullptr);
        struct tm* timeinfo = localtime(&now);

        int batPct = pmu.getBatteryPercent();
        bool charging = pmu.isCharging();
        bool wifiOk = (WiFi.status() == WL_CONNECTED);

        if (currentScreen == SCREEN_MAIN && !isRecordingAudio) {
            drawMainClockScreen(timeinfo, batPct, charging, wifiOk, bleClientConnected);
        } else if (currentScreen == SCREEN_AOD) {
            drawAodScreen(timeinfo);
        }
    }
}
