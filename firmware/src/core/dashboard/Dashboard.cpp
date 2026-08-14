#include "Dashboard.h"

#include "Settings.h"
#include "Utils.h"
#include <Arduino.h>
#include <HTTPClient.h>

Dashboard::Dashboard(ScreenManager *sm, GlobalTime *time) : m_sm(sm), m_time(time) {
    m_stockWidget = new StockWidget(*sm);
    m_weatherWidget = new WeatherWidget(*sm);
    m_weatherWidget->setup(); // configures colors + time source (no fetch)
    m_agendaWidget = new AgendaWidget(*sm);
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
    m_agendaPrev = 0;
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
    bool needAgenda = false;
    for (int orb = 0; orb < 5; orb++) {
        int type = settings.getOrbType(orb);
        String cfg = settings.getOrbConfig(orb);
        if (type == TILE_WEATHER) {
            needWeather = true;
        }
        if (type == TILE_AGENDA) {
            needAgenda = true;
        }
        if (type == TILE_STOCK && cfg.length() > 0) {
            bool changed = (cfg != m_stockSym[orb]);
            bool stale = (m_stockPrev[orb] == 0) || (millis() - m_stockPrev[orb] >= m_stockDelay);
            if (changed || stale) {
                fetchStock(orb, cfg);
            }
        }
        if (type == TILE_CUSTOM && cfg.startsWith("http")) {
            bool changed = (cfg != m_customCfg[orb]);
            bool stale = (m_customPrev[orb] == 0) || (millis() - m_customPrev[orb] >= m_customDelay);
            if (changed || stale) {
                fetchCustom(orb, cfg);
            }
        }
    }
    if (needWeather) {
        bool stale = (!m_wxValid) || (m_wxPrev == 0) || (millis() - m_wxPrev >= m_wxDelay);
        if (stale) {
            fetchWeather();
        }
    }
    if (needAgenda) {
        bool stale = (m_agendaPrev == 0) || (millis() - m_agendaPrev >= m_agendaDelay);
        if (stale) {
            m_agendaWidget->refresh();
            m_agendaPrev = millis();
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
    case TILE_TIMEDATE:
        return "td" + m_time->getTime() + m_time->getWeekday() + m_time->getDayAndMonth();
    case TILE_AGENDA:
        return m_agendaWidget->eventCount() > 0
                   ? ("a" + m_agendaWidget->eventWhen(0) + m_agendaWidget->eventTitle(0))
                   : ("az" + m_agendaWidget->statusText());
    case TILE_WEATHER:
        return m_wxValid ? ("w" + m_weatherWidget->getModel().getCurrentTemperature(0) + m_weatherWidget->getModel().getCurrentIcon()) : "wload";
    case TILE_STOCK:
        return m_stockModels[orb].getCurrentPrice() > 0
                   ? ("s" + config + m_stockModels[orb].getCurrentPrice(2) + m_stockModels[orb].getPercentChange(2))
                   : ("sload" + config);
    case TILE_CUSTOM:
        return "cu" + config + (config.startsWith("http") ? m_customVal[orb] : "");
    case TILE_COUNTDOWN:
        return "cd" + config + m_time->getDayAndMonth();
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
    case TILE_TIMEDATE:
        renderTimeDate(orb);
        break;
    case TILE_WEATHER:
        renderWeather(orb);
        break;
    case TILE_STOCK:
        renderStock(orb, orb);
        break;
    case TILE_AGENDA:
        renderAgenda(orb);
        break;
    case TILE_CUSTOM:
        renderCustom(orb, orb, config);
        break;
    case TILE_COUNTDOWN:
        renderCountdown(orb, config);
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

void Dashboard::renderTimeDate(int screen) {
    m_sm->selectScreen(screen);
    m_sm->fillScreen(TFT_BLACK);
    m_sm->setFont(DEFAULT_FONT);
    m_sm->setFontColor(TFT_WHITE);
    m_sm->drawCentreString(m_time->getTime(), ScreenCenterX, 96, 52);
    m_sm->setFontColor(TFT_SKYBLUE);
    m_sm->drawCentreString(m_time->getWeekday(), ScreenCenterX, 152, 20);
    m_sm->setFontColor(TFT_LIGHTGREY);
    m_sm->drawCentreString(m_time->getDayAndMonth(), ScreenCenterX, 184, 18);
}

void Dashboard::renderWeather(int screen) {
    if (!m_wxValid) {
        renderMessage(screen, "WEATHER", "...");
        return;
    }
    WeatherDataModel &wx = m_weatherWidget->getModel();
    m_sm->selectScreen(screen);
    m_sm->fillScreen(TFT_BLACK);
    // Current-conditions icon (240px source drawn at half size -> 120px), centred at top
    m_weatherWidget->drawWeatherIcon(screen, wx.getCurrentIcon(), 60, 6, 2);
    m_sm->setFont(DEFAULT_FONT);
    // Big temperature (model already appends the ° sign)
    String unit = settings.getMetric() ? "C" : "F";
    m_sm->setFontColor(TFT_WHITE);
    m_sm->drawCentreString(wx.getCurrentTemperature(0) + unit, ScreenCenterX, 158, 40);
    // High / Low footer
    m_sm->setFontColor(TFT_LIGHTGREY);
    m_sm->drawCentreString("H " + wx.getTodayHigh(0) + "   L " + wx.getTodayLow(0), ScreenCenterX, 200, 16);
}

void Dashboard::renderStock(int screen, int orb) {
    if (m_stockModels[orb].getCurrentPrice() > 0) {
        m_sm->setFont(DEFAULT_FONT);
        m_stockWidget->displayStock(orb, m_stockModels[orb], TFT_BLACK, TFT_WHITE); // baked-in themed stock screen
    } else {
        renderMessage(screen, m_stockSym[orb].length() ? m_stockSym[orb] : "STOCK", "...");
    }
}

void Dashboard::renderAgenda(int screen) {
    m_sm->selectScreen(screen);
    m_sm->fillScreen(TFT_BLACK);
    m_sm->setFont(DEFAULT_FONT);
    m_sm->setFontColor(TFT_SKYBLUE);
    m_sm->drawCentreString("UP NEXT", ScreenCenterX, 44, 15);

    if (m_agendaWidget->eventCount() == 0) {
        m_sm->setFontColor(TFT_WHITE);
        m_sm->drawFittedString(m_agendaWidget->statusText(), ScreenCenterX, ScreenCenterY + 15, 200, 90, Align::MiddleCenter);
        return;
    }

    uint32_t accent = (m_agendaWidget->eventCal(0) == 2) ? TFT_ORANGE : TFT_SKYBLUE;
    m_sm->setFontColor(accent);
    m_sm->drawCentreString(m_agendaWidget->eventWhen(0), ScreenCenterX, 80, 16);

    m_sm->setFontColor(TFT_WHITE);
    String lines[3];
    int n = wrapText(m_agendaWidget->eventTitle(0), 13, 3, lines);
    const int lineH = 30;
    int firstY = (ScreenCenterY + 28) - ((n - 1) * lineH) / 2;
    for (int i = 0; i < n; i++) {
        m_sm->drawCentreString(lines[i], ScreenCenterX, firstY + i * lineH, 20);
    }
}

void Dashboard::fetchCustom(int orb, const String &url) {
    m_customCfg[orb] = url;
    m_customPrev[orb] = millis();
    HTTPClient http;
    http.begin(url);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    int code = http.GET();
    if (code == HTTP_CODE_OK) {
        String body = http.getString();
        body.trim();
        if (body.length() > 140) {
            body = body.substring(0, 140);
        }
        m_customVal[orb] = body;
    } else {
        m_customVal[orb] = "err " + String(code);
    }
    http.end();
}

void Dashboard::renderCustom(int screen, int orb, const String &config) {
    m_sm->selectScreen(screen);
    m_sm->fillScreen(TFT_BLACK);
    m_sm->setFont(DEFAULT_FONT);
    String val = config.startsWith("http") ? m_customVal[orb] : config;
    if (val.length() == 0) {
        val = "(set in panel)";
    }
    m_sm->setFontColor(TFT_WHITE);
    String lines[4];
    int n = wrapText(val, 12, 4, lines);
    const int lineH = 30;
    int firstY = ScreenCenterY - ((n - 1) * lineH) / 2;
    for (int i = 0; i < n; i++) {
        m_sm->drawCentreString(lines[i], ScreenCenterX, firstY + i * lineH, 22);
    }
}

// Julian Day Number - lets us diff two calendar dates without timezone math.
static long julianDay(int y, int m, int d) {
    long a = (14 - m) / 12;
    long yy = y + 4800 - a;
    long mm = m + 12 * a - 3;
    return d + (153 * mm + 2) / 5 + 365L * yy + yy / 4 - yy / 100 + yy / 400 - 32045;
}

void Dashboard::renderCountdown(int screen, const String &config) {
    m_sm->selectScreen(screen);
    m_sm->fillScreen(TFT_BLACK);
    m_sm->setFont(DEFAULT_FONT);

    int bar = config.indexOf('|');
    String label = (bar > 0) ? config.substring(0, bar) : "Countdown";
    String dateStr = (bar >= 0) ? config.substring(bar + 1) : config;
    dateStr.trim();

    m_sm->setFontColor(TFT_SKYBLUE);
    m_sm->drawFittedString(label, ScreenCenterX, 58, 200, 40, Align::MiddleCenter);

    int y = dateStr.substring(0, 4).toInt();
    int mo = dateStr.substring(5, 7).toInt();
    int d = dateStr.substring(8, 10).toInt();
    if (y < 2020 || mo < 1 || mo > 12 || d < 1 || d > 31) {
        m_sm->setFontColor(TFT_WHITE);
        m_sm->drawFittedString("Label|YYYY-MM-DD", ScreenCenterX, ScreenCenterY + 30, 210, 80, Align::MiddleCenter);
        return;
    }
    if (m_time->getYear() < 2020) {
        m_sm->setFontColor(TFT_WHITE);
        m_sm->drawCentreString("...", ScreenCenterX, ScreenCenterY + 20, 40);
        return;
    }

    long days = julianDay(y, mo, d) - julianDay(m_time->getYear(), m_time->getMonth(), m_time->getDay());
    String big, sub;
    if (days == 0) {
        big = "Today";
    } else if (days > 0) {
        big = String(days);
        sub = (days == 1) ? "day" : "days";
    } else {
        big = String(-days);
        sub = (days == -1) ? "day ago" : "days ago";
    }

    m_sm->setFontColor(TFT_WHITE);
    m_sm->drawCentreString(big, ScreenCenterX, 145, 54);
    if (sub.length() > 0) {
        m_sm->setFontColor(TFT_LIGHTGREY);
        m_sm->drawCentreString(sub, ScreenCenterX, 196, 20);
    }
}

int Dashboard::wrapText(const String &text, int charsPerLine, int maxLines, String out[]) {
    int lineCount = 0;
    String remaining = text;
    remaining.trim();
    while (remaining.length() > 0 && lineCount < maxLines) {
        if ((int) remaining.length() <= charsPerLine) {
            out[lineCount++] = remaining;
            remaining = "";
            break;
        }
        int brk = -1;
        for (int i = charsPerLine; i > 0; i--) {
            if (remaining[i] == ' ') {
                brk = i;
                break;
            }
        }
        if (brk <= 0) {
            brk = charsPerLine;
        }
        out[lineCount++] = remaining.substring(0, brk);
        remaining = remaining.substring(brk);
        remaining.trim();
    }
    if (remaining.length() > 0 && lineCount > 0) {
        String &last = out[lineCount - 1];
        if ((int) last.length() > charsPerLine - 1) {
            last = last.substring(0, charsPerLine - 1);
        }
        last += "…";
    }
    return lineCount;
}
