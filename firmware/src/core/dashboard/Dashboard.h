#ifndef DASHBOARD_H
#define DASHBOARD_H

#include "GlobalTime.h"
#include "ScreenManager.h"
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

    void fetchWeather();
    void fetchStock(int orb, const String &symbol);

    String orbSignature(int orb, int type, const String &config);
    void renderOrb(int orb, int type, const String &config);
    void renderClock(int screen);
    void renderDate(int screen);
    void renderMessage(int screen, const String &title, const String &msg);
};

#endif // DASHBOARD_H
