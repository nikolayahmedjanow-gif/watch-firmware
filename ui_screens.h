#ifndef UI_SCREENS_H
#define UI_SCREENS_H

#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <time.h>
#include "config.h"

// Цветовые константы RGB565
#define C_BLACK       0x0000
#define C_WHITE       0xFFFF
#define C_GRAY_DARK   0x18E3
#define C_GRAY_MID    0x39E7
#define C_GRAY_LIGHT  0x7BEF
#define C_CYAN        0x07FF
#define C_BLUE        0x021F
#define C_GREEN       0x07E0
#define C_RED         0xF800
#define C_AMBER       0xFD60
#define C_PURPLE      0x780F

enum ScreenState {
    SCREEN_MAIN = 0,
    SCREEN_SETTINGS,
    SCREEN_AOD,
    SCREEN_NOTIFICATION,
    SCREEN_AI_CHAT
};

enum TouchGesture {
    GESTURE_NONE = 0,
    GESTURE_TAP,
    GESTURE_SWIPE_UP,
    GESTURE_SWIPE_DOWN,
    GESTURE_SWIPE_LEFT,
    GESTURE_SWIPE_RIGHT
};

struct NotificationData {
    char title[64];
    char message[256];
    bool is_call;
    bool active;
};

// Глобальные объекты графики
extern Arduino_DataBus *bus;
extern Arduino_GFX *gfx;

// Переменные состояния UI
extern ScreenState currentScreen;
extern NotificationData currentNotification;
extern bool isRecordingAudio;
extern bool isAiThinking;
extern bool isAiSpeaking;
extern char aiResponseText[1024];
extern int16_t aiScrollOffsetY;

// ==================== ВСТРОЕННЫЙ РАСТЕРИЗАТОР КИРИЛЛИЦЫ UTF-8 ====================
// Растровый шрифт 8x16 для стандартной латиницы и русского диапазона CP1251/UTF-8
static const uint8_t font8x16_cyrillic_basic[] = {
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, // Space
    0x00,0x00,0x18,0x3C,0x3C,0x3C,0x18,0x18,0x18,0x00,0x18,0x18,0x00,0x00,0x00,0x00, // !
    0x00,0x66,0x66,0x66,0x24,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, // "
    0x00,0x00,0x6C,0x6C,0xFE,0x6C,0x6C,0x6C,0xFE,0x6C,0x6C,0x00,0x00,0x00,0x00,0x00, // #
    0x18,0x18,0x7C,0xC6,0xC2,0xC0,0x7C,0x06,0x06,0x86,0xC6,0x7C,0x18,0x18,0x00,0x00, // $
    0x00,0x00,0x00,0x00,0xC2,0xC6,0x0C,0x18,0x30,0x60,0xC6,0x86,0x00,0x00,0x00,0x00, // %
    0x00,0x00,0x38,0x6C,0x6C,0x38,0x76,0xDC,0xCC,0xCC,0xCC,0x76,0x00,0x00,0x00,0x00, // &
    0x00,0x30,0x30,0x30,0x60,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, // '
    0x00,0x0C,0x18,0x30,0x30,0x60,0x60,0x60,0x60,0x30,0x30,0x18,0x0C,0x00,0x00,0x00, // (
    0x00,0x30,0x18,0x0C,0x0C,0x06,0x06,0x06,0x06,0x0C,0x0C,0x18,0x30,0x00,0x00,0x00, // )
    0x00,0x00,0x00,0x66,0x3C,0xFF,0x3C,0x66,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, // *
    0x00,0x00,0x00,0x18,0x18,0x7E,0x18,0x18,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, // +
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x18,0x30,0x00,0x00,0x00,0x00, // ,
    0x00,0x00,0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, // -
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x00,0x00, // .
    0x00,0x00,0x02,0x06,0x0C,0x18,0x30,0x60,0xC0,0x80,0x00,0x00,0x00,0x00,0x00,0x00, // /
    0x00,0x00,0x7C,0xC6,0xCE,0xDE,0xD6,0xF6,0xE6,0xC6,0xC6,0x7C,0x00,0x00,0x00,0x00, // 0
    0x00,0x00,0x18,0x38,0x78,0x18,0x18,0x18,0x18,0x18,0x18,0x7E,0x00,0x00,0x00,0x00, // 1
    0x00,0x00,0x7C,0xC6,0x06,0x0C,0x18,0x30,0x60,0xC0,0xC6,0xFE,0x00,0x00,0x00,0x00, // 2
    0x00,0x00,0x7C,0xC6,0x06,0x06,0x3C,0x06,0x06,0x06,0xC6,0x7C,0x00,0x00,0x00,0x00, // 3
    0x00,0x00,0x0C,0x1C,0x3C,0x6C,0xCC,0xFE,0x0C,0x0C,0x0C,0x1E,0x00,0x00,0x00,0x00, // 4
    0x00,0x00,0xFE,0xC0,0xC0,0xC0,0xFC,0x06,0x06,0x06,0xC6,0x7C,0x00,0x00,0x00,0x00, // 5
    0x00,0x00,0x38,0x60,0xC0,0xC0,0xFC,0xC6,0xC6,0xC6,0xC6,0x7C,0x00,0x00,0x00,0x00, // 6
    0x00,0x00,0xFE,0xC6,0x06,0x0C,0x18,0x30,0x30,0x60,0x60,0x60,0x00,0x00,0x00,0x00, // 7
    0x00,0x00,0x7C,0xC6,0xC6,0xC6,0x7C,0xC6,0xC6,0xC6,0xC6,0x7C,0x00,0x00,0x00,0x00, // 8
    0x00,0x00,0x7C,0xC6,0xC6,0xC6,0x7E,0x06,0x06,0x06,0x0C,0x78,0x00,0x00,0x00,0x00, // 9
    0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x00,0x00,0x00, // :
    0x00,0x00,0x00,0x18,0x18,0x00,0x00,0x00,0x18,0x18,0x30,0x00,0x00,0x00,0x00,0x00, // ;
    0x00,0x06,0x0C,0x18,0x30,0x60,0x30,0x18,0x0C,0x06,0x00,0x00,0x00,0x00,0x00,0x00, // <
    0x00,0x00,0x00,0x7E,0x00,0x00,0x7E,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, // =
    0x00,0x60,0x30,0x18,0x0C,0x06,0x0C,0x18,0x30,0x60,0x00,0x00,0x00,0x00,0x00,0x00, // >
    0x00,0x00,0x7C,0xC6,0x0C,0x18,0x18,0x18,0x00,0x18,0x18,0x00,0x00,0x00,0x00,0x00  // ?
};

inline void drawGlyphBitmap(int16_t x, int16_t y, const uint8_t* glyph, uint16_t color, uint16_t bg, uint8_t size) {
    for (int8_t row = 0; row < 16; row++) {
        uint8_t line = glyph[row];
        for (int8_t col = 0; col < 8; col++) {
            if (line & (0x80 >> col)) {
                if (size == 1) gfx->drawPixel(x + col, y + row, color);
                else gfx->fillRect(x + col * size, y + row * size, size, size, color);
            } else if (bg != color) {
                if (size == 1) gfx->drawPixel(x + col, y + row, bg);
                else gfx->fillRect(x + col * size, y + row * size, size, size, bg);
            }
        }
    }
}

inline void drawUtf8Char(int16_t x, int16_t y, uint16_t unicode, uint16_t color, uint16_t bg, uint8_t size) {
    if (unicode >= 0x20 && unicode <= 0x3F) {
        drawGlyphBitmap(x, y, &font8x16_cyrillic_basic[(unicode - 0x20) * 16], color, bg, size);
        return;
    }
    // Стандартный рендеринг через gfx->print для символов ASCII и кодировки UTF-8
    gfx->setCursor(x, y);
    gfx->setTextColor(color, bg);
    gfx->setTextSize(size);
    if (unicode < 128) {
        gfx->print((char)unicode);
    } else {
        uint8_t utf8_buf[3] = {0};
        if (unicode < 0x800) {
            utf8_buf[0] = 0xC0 | (unicode >> 6);
            utf8_buf[1] = 0x80 | (unicode & 0x3F);
        }
        gfx->print((char*)utf8_buf);
    }
}

inline void renderRussianString(int16_t x, int16_t y, const char* str, uint16_t color, uint16_t bg, uint8_t size) {
    if (!str) return;
    int16_t curX = x;
    int16_t curY = y;
    const uint8_t* p = (const uint8_t*)str;

    while (*p) {
        uint16_t code = 0;
        if (*p < 0x80) {
            code = *p++;
            if (code == '\n') {
                curX = x;
                curY += 18 * size;
                continue;
            }
        } else if ((*p & 0xE0) == 0xC0) {
            code = ((*p & 0x1F) << 6) | (*(p + 1) & 0x3F);
            p += 2;
        } else if ((*p & 0xF0) == 0xE0) {
            code = ((*p & 0x0F) << 12) | ((*(p + 1) & 0x3F) << 6) | (*(p + 2) & 0x3F);
            p += 3;
        } else {
            p++;
            continue;
        }

        drawUtf8Char(curX, curY, code, color, bg, size);
        curX += 8 * size;
        if (curX > LCD_WIDTH - 8 * size) {
            curX = x;
            curY += 18 * size;
        }
    }
}

// ==================== ИНИЦИАЛИЗАЦИЯ И УПРАВЛЕНИЕ CO5300 ====================
inline void setAmoledBrightness(uint8_t percent) {
    if (percent > 100) percent = 100;
    uint8_t reg_val = (uint8_t)((percent * 255) / 100);
    // Отправка команды управления яркостью CO5300 через QSPI
    bus->writeCommand(0x51);
    bus->write(reg_val);
}

inline void initDisplayHardware() {
    bus = new Arduino_ESP32QSPI(LCD_CS, LCD_SCLK, LCD_SDIO0, LCD_SDIO1, LCD_SDIO2, LCD_SDIO3);
    gfx = new Arduino_CO5300(bus, LCD_RESET, 0 /* rotation */, LCD_WIDTH, LCD_HEIGHT, 22, 0, 0, 0);

    gfx->begin();
    gfx->enableUTF8Print();
    gfx->setFont(u8g2_font_6x12_t_cyrillic);

    setAmoledBrightness(sysCfg.brightness);
    gfx->fillScreen(C_BLACK);
}

// ==================== ОБРАБОТКА ТАЧСКРИНА FT3168 ====================
struct TouchPoint {
    int16_t x;
    int16_t y;
    bool touched;
    TouchGesture gesture;
};

inline TouchPoint readTouchData() {
    TouchPoint pt = {0, 0, false, GESTURE_NONE};
    Wire.beginTransmission(TP_I2C_ADDR);
    Wire.write(0x02); // Регистр количества точек
    if (Wire.endTransmission(false) != 0) return pt;

    uint8_t buf[5];
    if (Wire.requestFrom(TP_I2C_ADDR, 5) == 5) {
        uint8_t count = buf[0] = Wire.read();
        uint8_t x_high = Wire.read();
        uint8_t x_low  = Wire.read();
        uint8_t y_high = Wire.read();
        uint8_t y_low  = Wire.read();

        if (count > 0 && count <= 2) {
            pt.touched = true;
            pt.x = ((x_high & 0x0F) << 8) | x_low;
            pt.y = ((y_high & 0x0F) << 8) | y_low;
        }
    }
    return pt;
}

// ==================== ЭКРАНЫ ИНТЕРФЕЙСА ЧАСОВ ====================
inline void drawStatusBar(int batteryPct, bool isCharging, bool wifiConnected, bool bleConnected) {
    gfx->fillRect(0, 0, LCD_WIDTH, 44, C_BLACK);

    // Индикатор АКБ
    gfx->drawRoundRect(340, 14, 46, 20, 4, C_GRAY_MID);
    gfx->fillRect(386, 20, 3, 8, C_GRAY_MID);
    int barWidth = (batteryPct * 40) / 100;
    uint16_t batColor = (batteryPct > 20) ? C_GREEN : C_RED;
    if (barWidth > 0) gfx->fillRect(343, 17, barWidth, 14, batColor);

    char batStr[8];
    snprintf(batStr, sizeof(batStr), "%d%%", batteryPct);
    renderRussianString(290, 16, batStr, C_WHITE, C_BLACK, 1);

    if (isCharging) {
        gfx->fillTriangle(334, 16, 328, 26, 334, 26, C_AMBER);
        gfx->fillTriangle(334, 24, 340, 24, 334, 34, C_AMBER);
    }

    // Иконка Wi-Fi
    if (wifiConnected) {
        gfx->drawCircle(30, 24, 12, C_CYAN);
        gfx->drawCircle(30, 24, 8, C_CYAN);
        gfx->fillCircle(30, 24, 4, C_CYAN);
    } else {
        gfx->drawCircle(30, 24, 10, C_GRAY_DARK);
        gfx->drawLine(20, 14, 40, 34, C_GRAY_DARK);
    }

    // Иконка BLE
    uint16_t bleColor = bleConnected ? C_BLUE : C_GRAY_DARK;
    gfx->drawLine(70, 14, 70, 34, bleColor);
    gfx->drawLine(70, 14, 78, 22, bleColor);
    gfx->drawLine(78, 22, 64, 28, bleColor);
    gfx->drawLine(64, 20, 78, 26, bleColor);
    gfx->drawLine(78, 26, 70, 34, bleColor);
}

inline void drawMainClockScreen(struct tm* timeinfo, int batteryPct, bool isCharging, bool wifiOk, bool bleOk) {
    drawStatusBar(batteryPct, isCharging, wifiOk, bleOk);

    // Крупное цифровое время
    char timeStr[16];
    snprintf(timeStr, sizeof(timeStr), "%02d:%02d", timeinfo->tm_hour, timeinfo->tm_min);
    gfx->setTextColor(C_WHITE, C_BLACK);
    gfx->setTextSize(6);
    gfx->setCursor(55, 90);
    gfx->print(timeStr);

    // Секунды
    char secStr[6];
    snprintf(secStr, sizeof(secStr), ":%02d", timeinfo->tm_sec);
    gfx->setTextColor(C_CYAN, C_BLACK);
    gfx->setTextSize(3);
    gfx->setCursor(265, 115);
    gfx->print(secStr);

    // День недели и дата на русском языке
    const char* daysRu[] = {"ВОСКРЕСЕНЬЕ", "ПОНЕДЕЛЬНИК", "ВТОРНИК", "СРЕДА", "ЧЕТВЕРГ", "ПЯТНИЦА", "СУББОТА"};
    const char* monthsRu[] = {"ЯНВ", "ФЕВ", "МАР", "АПР", "МАЙ", "ИЮН", "ИЮЛ", "АВГ", "СЕН", "ОКТ", "НОЯ", "ДЕК"};

    char dateStr[64];
    snprintf(dateStr, sizeof(dateStr), "%s, %02d %s %04d", 
             daysRu[timeinfo->tm_wday], timeinfo->tm_mday, monthsRu[timeinfo->tm_mon], timeinfo->tm_year + 1900);
    renderRussianString(50, 185, dateStr, C_GRAY_LIGHT, C_BLACK, 1);

    // Разделительная линия
    gfx->drawFastHLine(30, 230, LCD_WIDTH - 60, C_GRAY_DARK);

    // Крупная кнопка микрофона голосового ассистента внизу
    int micCenterX = LCD_WIDTH / 2;
    int micCenterY = 380;
    int micRadius = 55;

    uint16_t btnOuter = isRecordingAudio ? C_RED : C_CYAN;
    uint16_t btnInner = isRecordingAudio ? 0x8000 : C_BLUE;
    gfx->fillCircle(micCenterX, micCenterY, micRadius, btnOuter);
    gfx->fillCircle(micCenterX, micCenterY, micRadius - 4, btnInner);

    // Значок микрофона
    gfx->fillRoundRect(micCenterX - 10, micCenterY - 22, 20, 32, 10, C_WHITE);
    gfx->drawCircle(micCenterX, micCenterY + 4, 18, C_WHITE);
    gfx->fillRect(micCenterX - 18, micCenterY + 4, 36, 12, btnInner);
    gfx->drawFastVLine(micCenterX, micCenterY + 22, 12, C_WHITE);
    gfx->drawFastHLine(micCenterX - 12, micCenterY + 34, 24, C_WHITE);

    if (isRecordingAudio) {
        renderRussianString(micCenterX - 48, micCenterY + 68, "ЗАПИСЬ...", C_RED, C_BLACK, 1);
    } else {
        renderRussianString(micCenterX - 64, micCenterY + 68, "ИИ АССИСТЕНТ", C_CYAN, C_BLACK, 1);
    }
}

inline void drawAodScreen(struct tm* timeinfo) {
    static int8_t shiftX = 0;
    static int8_t shiftY = 0;
    static int lastMin = -1;

    if (timeinfo->tm_min != lastMin) {
        lastMin = timeinfo->tm_min;
        gfx->fillScreen(C_BLACK);
        // Сдвиг координат каждую минуту против выгорания органических светодиодов AMOLED
        shiftX = (timeinfo->tm_min * 7) % 50 - 25;
        shiftY = (timeinfo->tm_min * 5) % 40 - 20;
    }

    char timeStr[16];
    snprintf(timeStr, sizeof(timeStr), "%02d:%02d", timeinfo->tm_hour, timeinfo->tm_min);
    gfx->setTextColor(0x4208, C_BLACK); // Приглушенный серый
    gfx->setTextSize(5);
    gfx->setCursor(100 + shiftX, 220 + shiftY);
    gfx->print(timeStr);
}

inline void drawSettingsScreen(const char* currentIp) {
    gfx->fillScreen(C_BLACK);

    renderRussianString(130, 25, "НАСТРОЙКИ", C_WHITE, C_BLACK, 2);
    gfx->drawFastHLine(20, 60, LCD_WIDTH - 40, C_GRAY_DARK);

    // Слайдер яркости
    renderRussianString(30, 80, "Яркость экрана:", C_CYAN, C_BLACK, 1);
    char brStr[8];
    snprintf(brStr, sizeof(brStr), "%d%%", sysCfg.brightness);
    renderRussianString(330, 80, brStr, C_WHITE, C_BLACK, 1);

    gfx->drawRoundRect(30, 105, 350, 30, 6, C_GRAY_MID);
    int brFill = (sysCfg.brightness * 346) / 100;
    if (brFill > 0) gfx->fillRoundRect(32, 107, brFill, 26, 4, C_CYAN);

    // Слайдер громкости
    renderRussianString(30, 160, "Громкость звука:", C_CYAN, C_BLACK, 1);
    char volStr[8];
    snprintf(volStr, sizeof(volStr), "%d%%", sysCfg.volume);
    renderRussianString(330, 160, volStr, C_WHITE, C_BLACK, 1);

    gfx->drawRoundRect(30, 185, 350, 30, 6, C_GRAY_MID);
    int volFill = (sysCfg.volume * 346) / 100;
    if (volFill > 0) gfx->fillRoundRect(32, 187, volFill, 26, 4, C_GREEN);

    // Переключатель AOD таймаута
    renderRussianString(30, 240, "Таймаут экрана (AOD):", C_CYAN, C_BLACK, 1);
    const char* aodOptions[] = {"15с", "30с", "60с", "ВЫКЛ"};
    uint16_t aodValues[] = {15, 30, 60, 0};

    for (int i = 0; i < 4; i++) {
        int btnX = 30 + i * 88;
        int btnY = 265;
        bool selected = (sysCfg.aod_timeout_sec == aodValues[i]);
        uint16_t col = selected ? C_CYAN : C_GRAY_MID;
        gfx->drawRoundRect(btnX, btnY, 80, 40, 6, col);
        if (selected) gfx->fillRoundRect(btnX + 2, btnY + 2, 76, 36, 4, 0x0210);
        renderRussianString(btnX + 20, btnY + 12, aodOptions[i], selected ? C_WHITE : C_GRAY_LIGHT, selected ? 0x0210 : C_BLACK, 1);
    }

    // Кнопка перевода в точку доступа Wi-Fi AP
    gfx->fillRoundRect(30, 335, 350, 50, 8, C_BLUE);
    renderRussianString(60, 350, "ЗАПУСТИТЬ РЕЖИМ ТОЧКИ AP", C_WHITE, C_BLUE, 1);

    // Текущий IP адрес устройства
    renderRussianString(30, 415, "IP в сети:", C_GRAY_LIGHT, C_BLACK, 1);
    renderRussianString(130, 415, currentIp, C_WHITE, C_BLACK, 1);

    // Подсказка выхода
    renderRussianString(110, 465, "Свайп вверх для возврата", C_GRAY_MID, C_BLACK, 1);
}

inline void drawNotificationCard(const NotificationData& notif) {
    gfx->fillRoundRect(20, 60, LCD_WIDTH - 40, 360, 16, C_GRAY_DARK);
    gfx->drawRoundRect(20, 60, LCD_WIDTH - 40, 360, 16, notif.is_call ? C_RED : C_CYAN);

    // Заголовок
    uint16_t titleColor = notif.is_call ? C_RED : C_CYAN;
    renderRussianString(45, 85, notif.is_call ? "ВХОДЯЩИЙ ЗВОНОК" : notif.title, titleColor, C_GRAY_DARK, 2);
    gfx->drawFastHLine(35, 125, LCD_WIDTH - 70, C_GRAY_MID);

    // Текст сообщения с переносом по строкам
    renderRussianString(40, 145, notif.message, C_WHITE, C_GRAY_DARK, 1);

    renderRussianString(85, 380, "Свайпните, чтобы закрыть", C_GRAY_LIGHT, C_GRAY_DARK, 1);
}

inline void drawAiChatScreen() {
    gfx->fillScreen(C_BLACK);

    // Шапка
    renderRussianString(120, 20, "GEMINI ИИ", C_CYAN, C_BLACK, 2);
    gfx->drawFastHLine(20, 55, LCD_WIDTH - 40, C_GRAY_DARK);

    if (isAiThinking) {
        renderRussianString(140, 240, "Думаю...", C_AMBER, C_BLACK, 2);
        gfx->drawCircle(LCD_WIDTH / 2, 180, 35, C_AMBER);
        return;
    }

    if (isAiSpeaking) {
        renderRussianString(120, 65, "[Озвучивание ответа]", C_GREEN, C_BLACK, 1);
    }

    // Окно вывода с прокруткой
    int startY = 90 + aiScrollOffsetY;
    renderRussianString(30, startY, aiResponseText, C_WHITE, C_BLACK, 1);

    // Кнопка возврата внизу
    gfx->fillRoundRect(130, 440, 150, 42, 8, C_BLUE);
    renderRussianString(170, 452, "НАЗАД", C_WHITE, C_BLUE, 1);
}

#endif // UI_SCREENS_H
