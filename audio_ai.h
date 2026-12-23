#ifndef AUDIO_AI_H
#define AUDIO_AI_H

#include <Arduino.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "Audio.h"
#include "config.h"
#include "ui_screens.h"
#include "esp_heap_caps.h"
#include "driver/i2s.h"

// Параметры аудиозаписи (16 кГц, 16 бит, Моно)
#define AUDIO_SAMPLE_RATE     16000
#define RECORD_TIME_SECONDS   10
#define WAV_HEADER_SIZE       44
#define AUDIO_BUFFER_SIZE     (AUDIO_SAMPLE_RATE * 2 * RECORD_TIME_SECONDS + WAV_HEADER_SIZE)

extern Audio audioPlayer;
extern uint8_t* pcmRecordBuffer;
extern size_t recordedAudioBytes;

// ==================== ИНИЦИАЛИЗАЦИЯ И РЕГИСТРЫ КОДЕКА ES8311 ====================
inline void writeCodecRegister(uint8_t reg, uint8_t val) {
    Wire.beginTransmission(ES8311_ADDR);
    Wire.write(reg);
    Wire.write(val);
    Wire.endTransmission();
}

inline void initEs8311Codec() {
    // Выход включения усилителя низкой частоты (TCA9554 / EXIO или GPIO46)
    pinMode(PA_CTRL_PIN, OUTPUT);
    digitalWrite(PA_CTRL_PIN, LOW); // Отключаем УНЧ до начала воспроизведения

    // Сброс и запуск ES8311
    writeCodecRegister(0x00, 0x80); // Сброс
    delay(20);
    writeCodecRegister(0x00, 0x00);
    writeCodecRegister(0x01, 0x30); // Тактирование MCLK / BCLK
    writeCodecRegister(0x02, 0x10); // Предделители
    writeCodecRegister(0x03, 0x10); // Режим ЦАП
    writeCodecRegister(0x04, 0x10); // Режим АЦП
    writeCodecRegister(0x05, 0x00);
    writeCodecRegister(0x06, 0x00);
    writeCodecRegister(0x07, 0x00);
    writeCodecRegister(0x08, 0xFF);
    writeCodecRegister(0x09, 0x0C); // Формат I2S 16bit
    writeCodecRegister(0x0A, 0x0C);
    writeCodecRegister(0x0B, 0x00);
    writeCodecRegister(0x0C, 0x00);
    writeCodecRegister(0x0D, 0x01); // Включение опорного напряжения VREF
    writeCodecRegister(0x0E, 0x02);
    writeCodecRegister(0x0F, 0x44);
    writeCodecRegister(0x14, 0x1A); // Коэффициент усиления микрофона
    writeCodecRegister(0x17, 0xBF); // Громкость ЦАП
    writeCodecRegister(0x18, 0x00);
    writeCodecRegister(0x32, 0xC8); // Громкость динамика
}

inline void enableAudioAmplifier(bool enable) {
    Wire.beginTransmission(0x20);
    Wire.write(0x03);
    Wire.write(0xFB);
    Wire.endTransmission();

    Wire.beginTransmission(0x20);
    Wire.write(0x01);
    Wire.write(enable ? 0x04 : 0x00);
    Wire.endTransmission();

    pinMode(PA_CTRL_PIN, OUTPUT);
    digitalWrite(PA_CTRL_PIN, enable ? HIGH : LOW);
}


// ==================== НАСТРОЙКА ЗАПИСИ ЧЕРЕЗ I2S RX ====================
inline void setupI2sMicRecord() {
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
        .sample_rate = AUDIO_SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 8,
        .dma_buf_len = 512,
        .use_apll = false,
        .tx_desc_auto_clear = false,
        .fixed_mclk = 0
    };

    i2s_pin_config_t pin_config = {
        .bck_io_num = I2S_BCLK_PIN,
        .ws_io_num = I2S_LRCK_PIN,
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num = I2S_DIN_PIN
    };

    i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
    i2s_set_pin(I2S_NUM_0, &pin_config);
}

inline void writeWavHeader(uint8_t* buf, uint32_t pcmDataLen) {
    uint32_t totalDataLen = pcmDataLen + 36;
    uint32_t byteRate = AUDIO_SAMPLE_RATE * 1 * 2;

    memcpy(buf, "RIFF", 4);
    buf[4] = (uint8_t)(totalDataLen & 0xff);
    buf[5] = (uint8_t)((totalDataLen >> 8) & 0xff);
    buf[6] = (uint8_t)((totalDataLen >> 16) & 0xff);
    buf[7] = (uint8_t)((totalDataLen >> 24) & 0xff);
    memcpy(buf + 8, "WAVEfmt ", 8);
    buf[16] = 16; buf[17] = 0; buf[18] = 0; buf[19] = 0; // Subchunk1Size
    buf[20] = 1;  buf[21] = 0;                           // AudioFormat PCM
    buf[22] = 1;  buf[23] = 0;                           // NumChannels 1
    buf[24] = (uint8_t)(AUDIO_SAMPLE_RATE & 0xff);
    buf[25] = (uint8_t)((AUDIO_SAMPLE_RATE >> 8) & 0xff);
    buf[26] = (uint8_t)((AUDIO_SAMPLE_RATE >> 16) & 0xff);
    buf[27] = (uint8_t)((AUDIO_SAMPLE_RATE >> 24) & 0xff);
    buf[28] = (uint8_t)(byteRate & 0xff);
    buf[29] = (uint8_t)((byteRate >> 8) & 0xff);
    buf[30] = (uint8_t)((byteRate >> 16) & 0xff);
    buf[31] = (uint8_t)((byteRate >> 24) & 0xff);
    buf[32] = 2;  buf[33] = 0;                           // BlockAlign
    buf[34] = 16; buf[35] = 0;                           // BitsPerSample
    memcpy(buf + 36, "data", 4);
    buf[40] = (uint8_t)(pcmDataLen & 0xff);
    buf[41] = (uint8_t)((pcmDataLen >> 8) & 0xff);
    buf[42] = (uint8_t)((pcmDataLen >> 16) & 0xff);
    buf[43] = (uint8_t)((pcmDataLen >> 24) & 0xff);
}

// ==================== BASE64 КОДИРОВЩИК ДЛЯ PSRAM ====================
static const char b64_table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

inline String base64EncodeBuffer(const uint8_t* data, size_t inputLen) {
    String encoded = "";
    encoded.reserve(((inputLen + 2) / 3) * 4);

    size_t i = 0;
    while (i < inputLen) {
        uint32_t octet_a = i < inputLen ? data[i++] : 0;
        uint32_t octet_b = i < inputLen ? data[i++] : 0;
        uint32_t octet_c = i < inputLen ? data[i++] : 0;
        uint32_t triple = (octet_a << 16) | (octet_b << 8) | octet_c;

        encoded += b64_table[(triple >> 18) & 0x3F];
        encoded += b64_table[(triple >> 12) & 0x3F];
        encoded += (i > inputLen + 1) ? '=' : b64_table[(triple >> 6) & 0x3F];
        encoded += (i > inputLen) ? '=' : b64_table[triple & 0x3F];
    }
    return encoded;
}

// ==================== URL ENCODER ДЛЯ ЗАПРОСОВ GOOGLE TTS ====================
inline String urlEncode(const String& str) {
    String encodedString = "";
    char c;
    char code0;
    char code1;
    for (int i = 0; i < str.length(); i++) {
        c = str.charAt(i);
        if (isalnum(c)) {
            encodedString += c;
        } else if (c == ' ') {
            encodedString += "+";
        } else {
            code1 = (c & 0xf) + '0';
            if ((c & 0xf) > 9) code1 = (c & 0xf) - 10 + 'A';
            c = (c >> 4) & 0xf;
            code0 = c + '0';
            if (c > 9) code0 = c - 10 + 'A';
            encodedString += '%';
            encodedString += code0;
            encodedString += code1;
        }
    }
    return encodedString;
}

// ==================== GOOGLE GEMINI API И ПОТОКОВЫЙ ДВОЙНОЙ ВЫВОД ====================
inline void queryGeminiVoiceAssistant() {
    if (WiFi.status() != WL_CONNECTED) {
        snprintf(aiResponseText, sizeof(aiResponseText), "Ошибка: Wi-Fi не подключен!");
        isAiThinking = false;
        return;
    }

    isAiThinking = true;
    currentScreen = SCREEN_AI_CHAT;
    drawAiChatScreen();

    // Завершаем запись и формируем заголовок WAV
    writeWavHeader(pcmRecordBuffer, recordedAudioBytes);
    size_t fullWavSize = recordedAudioBytes + WAV_HEADER_SIZE;

    String audioBase64 = base64EncodeBuffer(pcmRecordBuffer, fullWavSize);

    WiFiClientSecure client;
    client.setInsecure(); // Для ускорения запросов без валидации всей цепочки сертификатов

    HTTPClient https;
    String url = "https://generativelanguage.googleapis.com/v1beta/models/";
    url += sysCfg.gemini_model;
    url += ":generateContent?key=";
    url += sysCfg.gemini_api_key;

    if (https.begin(client, url)) {
        https.addHeader("Content-Type", "application/json");

        // Формирование JSON запроса с голосом и системным промптом
        String payload = "{\"contents\":[{\"parts\":[";
        payload += "{\"text\":\"" + String(sysCfg.system_prompt) + "\"},";
        payload += "{\"inlineData\":{\"mimeType\":\"audio/wav\",\"data\":\"" + audioBase64 + "\"}}";
        payload += "]}],\"generationConfig\":{\"temperature\":0.4,\"maxOutputTokens\":256}}";

        int httpCode = https.POST(payload);
        if (httpCode == HTTP_CODE_OK) {
            String response = https.getString();
            JsonDocument doc;
            DeserializationError error = deserializeJson(doc, response);

            if (!error) {
                const char* reply = doc["candidates"][0]["content"]["parts"][0]["text"];
                if (reply) {
                    snprintf(aiResponseText, sizeof(aiResponseText), "%s", reply);
                } else {
                    snprintf(aiResponseText, sizeof(aiResponseText), "Пустой ответ от Gemini");
                }
            } else {
                snprintf(aiResponseText, sizeof(aiResponseText), "Ошибка парсинга JSON ответа");
            }
        } else {
            snprintf(aiResponseText, sizeof(aiResponseText), "Ошибка API: код %d", httpCode);
        }
        https.end();
    } else {
        snprintf(aiResponseText, sizeof(aiResponseText), "Не удалось открыть HTTPS сессию");
    }

    isAiThinking = false;
    isAiSpeaking = true;
    drawAiChatScreen();

    // Воспроизведение через Google Translate TTS
    enableAudioAmplifier(true);
    audioPlayer.setPinout(I2S_BCLK_PIN, I2S_LRCK_PIN, I2S_DOUT_PIN, I2S_MCLK_PIN);
    audioPlayer.setVolume((sysCfg.volume * 21) / 100); // шкала 0..21

    // Разбивка ответа на предложения для Google TTS
    String fullText = String(aiResponseText);
    fullText.replace("\n", " ");
    int startIdx = 0;

    while (startIdx < fullText.length()) {
        int endIdx = fullText.indexOf('.', startIdx);
        if (endIdx == -1) endIdx = fullText.length();
        else endIdx += 1;

        String sentence = fullText.substring(startIdx, endIdx);
        sentence.trim();
        startIdx = endIdx;

        if (sentence.length() > 0) {
            if (sentence.length() > 140) sentence = sentence.substring(0, 140);
            String ttsUrl = "http://translate.google.com/translate_tts?ie=UTF-8&client=tw-ob&tl=ru&q=";
            ttsUrl += urlEncode(sentence);

            audioPlayer.connecttohost(ttsUrl.c_str());
            while (audioPlayer.isRunning()) {
                audioPlayer.loop();
                delay(1);
            }
        }
    }

    enableAudioAmplifier(false);
    isAiSpeaking = false;
    drawAiChatScreen();
}

#endif // AUDIO_AI_H