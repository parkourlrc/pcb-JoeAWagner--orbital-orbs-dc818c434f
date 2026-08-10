#include "AgendaWidget.h"

#include "Settings.h"
#include "Utils.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

AgendaWidget::AgendaWidget(ScreenManager &manager) : Widget(manager) {
    m_status = "Loading agenda...";
}

void AgendaWidget::setup() {
}

bool AgendaWidget::fetchAgenda() {
    String url = settings.getCalendarUrl();
    m_loadedUrl = url;
    m_count = 0;

    if (url.length() == 0) {
        m_status = "Set calendar URL in web panel";
        return false;
    }

    // Apps Script web apps redirect (302) to googleusercontent.com over HTTPS
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.begin(client, url);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    int code = http.GET();
    if (code != HTTP_CODE_OK) {
        http.end();
        m_status = "Calendar error " + String(code);
        return false;
    }
    String payload = http.getString();
    http.end();

    JsonDocument doc;
    if (deserializeJson(doc, payload)) {
        m_status = "Calendar parse error";
        return false;
    }

    for (JsonObject e : doc["events"].as<JsonArray>()) {
        if (m_count >= MAX_EVENTS) {
            break;
        }
        m_when[m_count] = e["when"].as<String>();
        m_title[m_count] = e["title"].as<String>();
        m_cal[m_count] = e["cal"].as<int>();
        m_count++;
    }
    if (m_count == 0) {
        m_status = "No upcoming events";
    }
    return true;
}

void AgendaWidget::update(bool force) {
    String url = settings.getCalendarUrl();
    bool urlChanged = (url != m_loadedUrl);
    bool timeToRefresh = (m_delayPrev == 0) || (millis() - m_delayPrev) >= m_delay;
    if (!force && !urlChanged && !timeToRefresh) {
        return;
    }
    setBusy(true);
    fetchAgenda();
    setBusy(false);
    m_delayPrev = millis();
    m_changed = true;
}

// Word-wrap text into at most maxLines lines of about charsPerLine characters,
// breaking on spaces. A too-long result gets an ellipsis on the last line.
static int wrapText(const String &text, int charsPerLine, int maxLines, String out[]) {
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
            brk = charsPerLine; // no space found - hard break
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
        last += "…"; // ellipsis
    }
    return lineCount;
}

void AgendaWidget::drawEventOrb(int screen, int index) {
    m_manager.selectScreen(screen);
    m_manager.fillScreen(TFT_BLACK);
    m_manager.setFont(DEFAULT_FONT);

    // "when" line - fixed size so every orb matches
    uint32_t accent = (m_cal[index] == 2) ? TFT_ORANGE : TFT_SKYBLUE;
    m_manager.setFontColor(accent);
    m_manager.drawCentreString(m_when[index], ScreenCenterX, 60, 18);

    // title - fixed size, word-wrapped and vertically centered in the lower area
    m_manager.setFontColor(TFT_WHITE);
    const int titleFont = 22;
    const int lineH = 32;
    String lines[3];
    int n = wrapText(m_title[index], 13, 3, lines);
    if (n == 0) {
        return;
    }
    int centreY = ScreenCenterY + 22;
    int firstY = centreY - ((n - 1) * lineH) / 2;
    for (int i = 0; i < n; i++) {
        m_manager.drawCentreString(lines[i], ScreenCenterX, firstY + i * lineH, titleFont);
    }
}

void AgendaWidget::draw(bool force) {
    if (!m_changed && !force) {
        return;
    }
    m_changed = false;

    for (int i = 0; i < 5; i++) {
        if (i < m_count) {
            drawEventOrb(i, i);
        } else if (m_count == 0 && i == 2) {
            // No events / not configured: show a status message on the centre orb
            m_manager.selectScreen(2);
            m_manager.fillScreen(TFT_BLACK);
            m_manager.setFont(DEFAULT_FONT);
            m_manager.setFontColor(TFT_SKYBLUE);
            m_manager.drawCentreString("AGENDA", ScreenCenterX, 70, 18);
            m_manager.setFontColor(TFT_WHITE);
            m_manager.drawFittedString(m_status, ScreenCenterX, ScreenCenterY + 20, 210, 90, Align::MiddleCenter);
        } else {
            m_manager.selectScreen(i);
            m_manager.fillScreen(TFT_BLACK);
        }
    }
}

void AgendaWidget::buttonPressed(uint8_t buttonId, ButtonState state) {
}

String AgendaWidget::getName() {
    return "Agenda";
}
