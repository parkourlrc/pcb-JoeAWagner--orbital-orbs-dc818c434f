#include "Dashboard.h"

#include "Settings.h"
#include "Utils.h"
#include "config_helper.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <math.h>

Dashboard::Dashboard(ScreenManager *sm, GlobalTime *time) : m_sm(sm), m_time(time) {}

void Dashboard::invalidate() {
    m_fullRedraw = true;
    for (int i = 0; i < 5; i++) {
        m_lastSig[i] = "";
        m_stockPrev[i] = 0;
        m_stockSym[i] = "";
        m_stockPrice[i] = 0;
    }
    m_wxPrev = 0;
    m_wxValid = false;
}

// ---------------- data fetching ----------------

void Dashboard::fetchWeather() {
    m_wxPrev = millis();
    String units = settings.getMetric() ? "metric" : "us";
    String url = "https://weather.visualcrossing.com/VisualCrossingWebServices/rest/services/timeline/" +
                 settings.getWeatherLocation() + "/today?key=" + String(WEATHER_API_KEY) +
                 "&unitGroup=" + units + "&include=current";
    HTTPClient http;
    http.begin(url);
    int code = http.GET();
    if (code > 0) {
        JsonDocument doc;
        if (!deserializeJson(doc, http.getString())) {
            m_wxTemp = doc["currentConditions"]["temp"].as<float>();
            m_wxCond = doc["currentConditions"]["conditions"].as<String>();
            m_wxValid = true;
        }
    }
    http.end();
}

void Dashboard::fetchStock(int orb, const String &symbol) {
    m_stockSym[orb] = symbol;
    m_stockPrev[orb] = millis();
    String url = "https://api.twelvedata.com/quote?apikey=e03fc53524454ab8b65d91b23c669cc5&symbol=" + symbol;
    HTTPClient http;
    http.begin(url);
    int code = http.GET();
    if (code > 0) {
        JsonDocument doc;
        if (!deserializeJson(doc, http.getString())) {
            float price = doc["close"].as<float>();
            if (price > 0) {
                m_stockPrice[orb] = price;
                m_stockPct[orb] = doc["percent_change"].as<float>();
            }
        }
    }
    http.end();
}

void Dashboard::update() {
    bool needWeather = false;
    for (int orb = 0; orb < 5; orb++) {
        int type = settings.getOrbType(orb);
        String cfg = settings.getOrbConfig(orb);
        if (type == TILE_WEATHER) {
            needWeather = true;
        }
        if (type == TILE_STOCK && cfg.length() > 0) {
            bool changed = (cfg != m_stockSym[orb]);
            bool stale = (m_stockPrev[orb] == 0) || (millis() - m_stockPrev[orb] >= m_stockDelay);
            if (changed || stale) {
                fetchStock(orb, cfg);
            }
        }
    }
    if (needWeather) {
        bool stale = (!m_wxValid) || (m_wxPrev == 0) || (millis() - m_wxPrev >= m_wxDelay);
        if (stale) {
            fetchWeather();
        }
    }
}

// ---------------- drawing ----------------

String Dashboard::orbSignature(int orb, int type, const String &config) {
    switch (type) {
    case TILE_CLOCK:
        return "c" + m_time->getTime();
    case TILE_DATE:
        return "d" + m_time->getWeekday() + m_time->getDayAndMonth();
    case TILE_WEATHER:
        return m_wxValid ? ("w" + String((int) round(m_wxTemp)) + m_wxCond + (settings.getMetric() ? "C" : "F")) : "wload";
    case TILE_STOCK:
        return m_stockPrice[orb] > 0 ? ("s" + config + String(m_stockPrice[orb], 2) + String(m_stockPct[orb], 2)) : ("sload" + config);
    default:
        return "off";
    }
}

void Dashboard::draw() {
    for (int orb = 0; orb < 5; orb++) {
        int type = settings.getOrbType(orb);
        String cfg = settings.getOrbConfig(orb);
        String sig = orbSignature(orb, type, cfg);
        if (m_fullRedraw || sig != m_lastSig[orb]) {
            renderOrb(orb, type, cfg);
            m_lastSig[orb] = sig;
        }
    }
    m_fullRedraw = false;
}

void Dashboard::renderOrb(int orb, int type, const String &config) {
    switch (type) {
    case TILE_CLOCK:
        renderClock(orb);
        break;
    case TILE_DATE:
        renderDate(orb);
        break;
    case TILE_WEATHER:
        renderWeather(orb);
        break;
    case TILE_STOCK:
        renderStock(orb, orb);
        break;
    default:
        m_sm->selectScreen(orb);
        m_sm->fillScreen(TFT_BLACK);
        break;
    }
}

void Dashboard::renderMessage(int screen, const String &title, const String &msg) {
    m_sm->selectScreen(screen);
    m_sm->fillScreen(TFT_BLACK);
    m_sm->setFont(DEFAULT_FONT);
    m_sm->setFontColor(TFT_SKYBLUE);
    m_sm->drawCentreString(title, ScreenCenterX, 55, 16);
    m_sm->setFontColor(TFT_WHITE);
    m_sm->drawFittedString(msg, ScreenCenterX, ScreenCenterY + 15, 200, 90, Align::MiddleCenter);
}

void Dashboard::renderClock(int screen) {
    m_sm->selectScreen(screen);
    m_sm->fillScreen(TFT_BLACK);
    m_sm->setFont(DEFAULT_FONT);
    m_sm->setFontColor(TFT_SKYBLUE);
    m_sm->drawCentreString("TIME", ScreenCenterX, 52, 16);
    m_sm->setFontColor(TFT_WHITE);
    m_sm->drawFittedString(m_time->getTime(), ScreenCenterX, ScreenCenterY + 18, 200, 96, Align::MiddleCenter);
}

void Dashboard::renderDate(int screen) {
    m_sm->selectScreen(screen);
    m_sm->fillScreen(TFT_BLACK);
    m_sm->setFont(DEFAULT_FONT);
    m_sm->setFontColor(TFT_SKYBLUE);
    m_sm->drawFittedString(m_time->getWeekday(), ScreenCenterX, 78, 200, 44, Align::MiddleCenter);
    m_sm->setFontColor(TFT_WHITE);
    m_sm->drawFittedString(m_time->getDayAndMonth(), ScreenCenterX, ScreenCenterY + 34, 200, 56, Align::MiddleCenter);
}

void Dashboard::renderWeather(int screen) {
    if (!m_wxValid) {
        renderMessage(screen, "WEATHER", "...");
        return;
    }
    m_sm->selectScreen(screen);
    m_sm->fillScreen(TFT_BLACK);
    m_sm->setFont(DEFAULT_FONT);
    m_sm->setFontColor(TFT_SKYBLUE);
    m_sm->drawCentreString("WEATHER", ScreenCenterX, 48, 16);
    String temp = String((int) round(m_wxTemp)) + (settings.getMetric() ? "°C" : "°F");
    m_sm->setFontColor(TFT_WHITE);
    m_sm->drawFittedString(temp, ScreenCenterX, ScreenCenterY - 8, 180, 72, Align::MiddleCenter);
    m_sm->setFontColor(TFT_LIGHTGREY);
    m_sm->drawFittedString(m_wxCond, ScreenCenterX, ScreenCenterY + 62, 200, 42, Align::MiddleCenter);
}

void Dashboard::renderStock(int screen, int orb) {
    if (m_stockPrice[orb] <= 0) {
        renderMessage(screen, m_stockSym[orb].length() ? m_stockSym[orb] : "STOCK", "...");
        return;
    }
    m_sm->selectScreen(screen);
    m_sm->fillScreen(TFT_BLACK);
    m_sm->setFont(DEFAULT_FONT);
    m_sm->setFontColor(TFT_SKYBLUE);
    m_sm->drawFittedString(m_stockSym[orb], ScreenCenterX, 50, 200, 34, Align::MiddleCenter);
    m_sm->setFontColor(TFT_WHITE);
    m_sm->drawFittedString(String(m_stockPrice[orb], 2), ScreenCenterX, ScreenCenterY + 6, 200, 70, Align::MiddleCenter);
    float pct = m_stockPct[orb];
    String pctStr = (pct >= 0 ? "+" : "") + String(pct, 2) + "%";
    m_sm->setFontColor(pct >= 0 ? TFT_GREEN : TFT_RED);
    m_sm->drawCentreString(pctStr, ScreenCenterX, ScreenCenterY + 74, 16);
}
