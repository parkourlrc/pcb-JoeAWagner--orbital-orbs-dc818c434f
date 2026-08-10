#ifndef DASHBOARD_H
#define DASHBOARD_H

#include "GlobalTime.h"
#include "ScreenManager.h"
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
// mode). Data is fetched as needed and cached; tiles only redraw when their
// content changes to avoid flicker.
class Dashboard {
public:
    Dashboard(ScreenManager *sm, GlobalTime *time);

    void update();          // fetch/refresh data as needed
    void draw();            // redraw any orb whose content changed
    void invalidate();      // force a full redraw of all orbs next draw()

private:
    ScreenManager *m_sm;
    GlobalTime *m_time;

    bool m_fullRedraw = true;
    String m_lastSig[5]; // last-rendered content signature per orb

    // Shared weather cache (all weather tiles use the same location)
    bool m_wxValid = false;
    float m_wxTemp = 0;
    String m_wxCond;
    unsigned long m_wxPrev = 0;
    const unsigned long m_wxDelay = 600000; // 10 min

    // Per-orb stock cache
    String m_stockSym[5];
    float m_stockPrice[5] = {0, 0, 0, 0, 0};
    float m_stockPct[5] = {0, 0, 0, 0, 0};
    unsigned long m_stockPrev[5] = {0, 0, 0, 0, 0};
    const unsigned long m_stockDelay = 300000; // 5 min

    void fetchWeather();
    void fetchStock(int orb, const String &symbol);

    String orbSignature(int orb, int type, const String &config);
    void renderOrb(int orb, int type, const String &config);
    void renderClock(int screen);
    void renderDate(int screen);
    void renderWeather(int screen);
    void renderStock(int screen, int orb);
    void renderMessage(int screen, const String &title, const String &msg);
};

#endif // DASHBOARD_H
