/**
 * Orbital Orbs - Google Calendar agenda proxy (Google Apps Script)
 *
 * Returns your upcoming events from one or more Google calendars as compact
 * JSON that the Agenda widget on the orbs fetches. It runs as YOU, so it can
 * read your private calendars, and it expands recurring events + handles
 * timezones on Google's servers (the ESP32 just reads the result).
 *
 * ── Setup ──────────────────────────────────────────────────────────────────
 * 1. Go to https://script.google.com  ->  New project.
 * 2. Delete the sample code and paste this whole file in.
 * 3. In CALENDAR_IDS below, list the calendars you want:
 *      - "primary" is your main calendar.
 *      - For a second calendar, open Google Calendar -> that calendar's
 *        Settings -> "Integrate calendar" -> copy the "Calendar ID"
 *        (looks like ...@group.calendar.google.com) and paste it in.
 * 4. Deploy -> New deployment -> type "Web app".
 *      - Execute as: Me
 *      - Who has access: Anyone
 *      - Deploy, then Authorize access (approve the calendar permission).
 * 5. Copy the Web app URL (ends in /exec) and paste it into the orbs' web
 *    control panel under "Calendar / Agenda". Treat that URL like a password.
 * ────────────────────────────────────────────────────────────────────────────
 */

// Friendly day label: "Today", "Tomorrow", or the weekday ("Mon").
function dayLabel(start, tz, now) {
  var d = Utilities.formatDate(start, tz, "yyyy-MM-dd");
  var today = Utilities.formatDate(now, tz, "yyyy-MM-dd");
  var tomorrow = Utilities.formatDate(new Date(now.getTime() + 86400000), tz, "yyyy-MM-dd");
  if (d === today) { return "Today"; }
  if (d === tomorrow) { return "Tomorrow"; }
  return Utilities.formatDate(start, tz, "EEE");
}

function doGet() {
  // Which calendars to include. Add/remove entries as needed.
  var CALENDAR_IDS = [
    "primary",
    "REPLACE_WITH_SECOND_CALENDAR_ID@group.calendar.google.com"
  ];
  var DAYS_AHEAD = 7;   // how far ahead to look
  var MAX_EVENTS = 10;  // cap the number returned

  var now = new Date();
  var end = new Date(now.getTime() + DAYS_AHEAD * 24 * 60 * 60 * 1000);
  var tz = Session.getScriptTimeZone();
  var all = [];

  for (var c = 0; c < CALENDAR_IDS.length; c++) {
    var cal = CalendarApp.getCalendarById(CALENDAR_IDS[c]);
    if (!cal) { continue; } // skip an ID you don't have access to
    var events = cal.getEvents(now, end); // recurring events are expanded here
    for (var i = 0; i < events.length; i++) {
      var e = events[i];
      var start = e.getStartTime();
      var when;
      if (e.isAllDayEvent()) {
        when = dayLabel(start, tz, now) + " all day";
      } else {
        var mins = Math.round((start.getTime() - now.getTime()) / 60000);
        if (mins >= 0 && mins < 60) {
          when = (mins <= 1) ? "now" : ("in " + mins + " min");
        } else {
          when = dayLabel(start, tz, now) + " " + Utilities.formatDate(start, tz, "h:mm a");
        }
      }
      all.push({ start: start.getTime(), when: when, title: e.getTitle(), cal: c + 1 });
    }
  }

  all.sort(function(a, b) { return a.start - b.start; });
  all = all.slice(0, MAX_EVENTS);

  var out = { events: all.map(function(e) {
    return { when: e.when, title: e.title, cal: e.cal };
  }) };

  return ContentService
    .createTextOutput(JSON.stringify(out))
    .setMimeType(ContentService.MimeType.JSON);
}
