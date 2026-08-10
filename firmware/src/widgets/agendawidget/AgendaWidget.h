#ifndef AGENDA_WIDGET_H
#define AGENDA_WIDGET_H

#include "Widget.h"

// Shows the next few upcoming calendar events - one event per orb. Data comes
// from a Google Apps Script web app (configured in the web panel) that merges
// the user's calendars and returns compact JSON. See references/ for the script.
class AgendaWidget : public Widget {
public:
    AgendaWidget(ScreenManager &manager);
    void setup() override;
    void update(bool force = false) override;
    void draw(bool force = false) override;
    void buttonPressed(uint8_t buttonId, ButtonState state) override;
    String getName() override;

    // Exposed so the per-orb dashboard "Up Next" tile can reuse the fetch
    bool refresh() { return fetchAgenda(); }
    int eventCount() const { return m_count; }
    String eventWhen(int i) { return m_when[i]; }
    String eventTitle(int i) { return m_title[i]; }
    int eventCal(int i) { return m_cal[i]; }
    String statusText() { return m_status; }

private:
    static const int MAX_EVENTS = 5; // one per orb

    bool fetchAgenda();
    void drawEventOrb(int screen, int index);

    String m_when[MAX_EVENTS];
    String m_title[MAX_EVENTS];
    int m_cal[MAX_EVENTS] = {0, 0, 0, 0, 0};
    int m_count = 0;

    String m_loadedUrl;
    bool m_changed = true;
    String m_status; // shown when there are no events / not configured

    unsigned long m_delay = 900000; // refresh every 15 min
    unsigned long m_delayPrev = 0;
};

#endif // AGENDA_WIDGET_H
