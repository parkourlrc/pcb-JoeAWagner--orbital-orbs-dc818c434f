#include "Dashboard.h"

#include "Settings.h"
#include "Utils.h"
#include <Arduino.h>

Dashboard::Dashboard(ScreenManager *sm, GlobalTime *time) : m_sm(sm), m_time(time) {
    m_stockWidget = new StockWidget(*sm);
    m_weatherWidget = new WeatherWidget(*sm);
    m_weatherWidget->setup(); // configures colors + time source (no fetch)
}

void Dashboard::invalidate() {
    m_fullRedraw = true;
    for (int i = 0; i < 5; i++) {
        m_lastSig[i] = "";
        m_stockPrev[i] = 0;
        m_stockSym[i] = "";
        m_stockModels[i].setCurrentPrice(0); // force "loading" until refetched
    }
    m_wxPrev = 0;
    m_wxValid = false;
}

// ---------------- data fetching ----------------

void Dashboard::fetchWeather() {
    m_wxPrev = millis();
    m_wxValid = m_weatherWidget->getWeatherData();
}

void Dashboard::fetchStock(int orb, const String &symbol) {
    m_stockSym[orb] = symbol;
    m_stockPrev[orb] = millis();
    m_stockModels[orb].setSymbol(symbol);
    m_stockWidget->getStockData(m_stockModels[orb]);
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
        return m_wxValid ? ("w" + m_weatherWidget->getModel().getCurrentTemperature(0) + m_weatherWidget->getModel().getCurrentIcon()) : "wload";
    case TILE_STOCK:
        return m_stockModels[orb].getCurrentPrice() > 0
                   ? ("s" + config + m_stockModels[orb].getCurrentPrice(2) + m_stockModels[orb].getPercentChange(2))
                   : ("sload" + config);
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
        if (m_wxValid) {
            m_sm->setFont(DEFAULT_FONT);
            m_weatherWidget->singleWeatherDeg(orb); // baked-in themed temperature screen
        } else {
            renderMessage(orb, "WEATHER", "...");
        }
        break;
    case TILE_STOCK:
        if (m_stockModels[orb].getCurrentPrice() > 0) {
            m_sm->setFont(DEFAULT_FONT);
            m_stockWidget->displayStock(orb, m_stockModels[orb], TFT_BLACK, TFT_WHITE); // baked-in themed stock screen
        } else {
            renderMessage(orb, m_stockSym[orb].length() ? m_stockSym[orb] : "STOCK", "...");
        }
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
