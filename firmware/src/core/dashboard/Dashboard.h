#ifndef DASHBOARD_H
#define DASHBOARD_H

#include "GlobalTime.h"
#include "ScreenManager.h"
#include "agendawidget/AgendaWidget.h"
#include "stockwidget/StockWidget.h"
#include "weatherwidget/WeatherWidget.h"
#include <Arduino.h>

// Tile types that can be assigned to an individual orb in dashboard mode.
enum OrbTileType {
    TILE_OFF = 0,
    TILE_CLOCK = 1,
    TILE_DATE = 2,
    TILE_WEATHER = 3,
    TILE_STOCK = 4,
    TILE_TIMEDATE = 5, // time + date combined on one orb
    TILE_AGENDA = 6,   // next upcoming calendar event ("Up Next")
    TILE_CUSTOM = 7,   // static text, or a value fetched from a URL in the config
    TILE_COUNTDOWN = 8, // days until a date; config is "Label|YYYY-MM-DD"
};

// Renders each of the 5 orbs independently from its assigned tile (dashboard
// mode). Weather and stock tiles reuse the real widgets' baked-in rendering so
// they match the normal full-screen look. Tiles only redraw when their content
// changes (anti-flicker).
class Dashboard {
public:
    Dashboard(ScreenManager *sm, GlobalTime *time);

    void update();     // fetch/refresh data as needed
    void draw();       // redraw any orb whose content changed
    void invalidate(); // force a full redraw + refetch next update/draw

private:
    ScreenManager *m_sm;
    GlobalTime *m_time;
    StockWidget *m_stockWidget;     // reused for its themed single-stock rendering
    WeatherWidget *m_weatherWidget; // reused for its themed weather rendering
    AgendaWidget *m_agendaWidget;   // reused for the "Up Next" calendar fetch

    bool m_fullRedraw = true;
    String m_lastSig[5];

    // Shared weather (all weather tiles show the same configured location)
    bool m_wxValid = false;
    unsigned long m_wxPrev = 0;
    const unsigned long m_wxDelay = 600000; // 10 min

    // Per-orb stock data
    StockDataModel m_stockModels[5];
    String m_stockSym[5];
    unsigned long m_stockPrev[5] = {0, 0, 0, 0, 0};
    const unsigned long m_stockDelay = 300000; // 5 min

    // Agenda ("Up Next")
    unsigned long m_agendaPrev = 0;
    const unsigned long m_agendaDelay = 900000; // 15 min

    // Custom tiles that fetch from a URL (per orb)
    String m_customVal[5];
    String m_customCfg[5];
    unsigned long m_customPrev[5] = {0, 0, 0, 0, 0};
    const unsigned long m_customDelay = 300000; // 5 min

    void fetchWeather();
    void fetchStock(int orb, const String &symbol);
    void fetchCustom(int orb, const String &url);

    String orbSignature(int orb, int type, const String &config);
    void renderOrb(int orb, int type, const String &config);
    void renderClock(int screen);
    void renderDate(int screen);
    void renderTimeDate(int screen);
    void renderWeather(int screen);
    void renderStock(int screen, int orb);
    void renderAgenda(int screen);
    void renderCustom(int screen, int orb, const String &config);
    void renderCountdown(int screen, const String &config);
    void renderMessage(int screen, const String &title, const String &msg);
    int wrapText(const String &text, int charsPerLine, int maxLines, String out[]);
};

#endif // DASHBOARD_H
