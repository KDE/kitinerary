/*
    SPDX-FileCopyrightText: 2026 David Pilarčík <meow@charliecat.space>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "calendarlinkextractor_p.h"

#include <KItinerary/Place>

#include <QDate>
#include <QDateTime>
#include <QTimeZone>
#include <QUrl>
#include <QUrlQuery>

using namespace Qt::Literals;
using namespace KItinerary;

// Google Calendar links use '+' for spaces (application/x-www-form-urlencoded),
// which QUrlQuery does not decode on its own (unlike percent-encoding).
static QString decodeGoogleCalendarValue(const QUrlQuery &query, const QString &key)
{
    return query.queryItemValue(key, QUrl::FullyDecoded).replace('+'_L1, ' '_L1);
}

// Google Calendar "Add to Calendar" links encode dates as either
// yyyyMMdd (all-day events) or yyyyMMdd'T'HHmmss'Z' (timed, always UTC).
static QDateTime parseGoogleCalendarDateTime(QStringView s)
{
    if (s.size() == "yyyyMMdd"_L1.size()) {
        const auto date = QDate::fromString(s, u"yyyyMMdd");
        return date.isValid() ? QDateTime(date, QTime(0, 0)) : QDateTime();
    }

    const auto isUtc = s.endsWith('Z'_L1);
    if (isUtc) {
        s.chop(1);
    }
    auto dt = QDateTime::fromString(s, u"yyyyMMddTHHmmss");
    if (isUtc && dt.isValid()) {
        dt.setTimeZone(QTimeZone::UTC);
    }
    return dt;
}

static Event eventFromGoogleCalendarUrl(const QUrl &url)
{
    // URL Examples
    // https://calendar.google.com/calendar/render?action=TEMPLATE&dates=20260825T154500Z%2F20260825T160000Z&details=desc&location=location&text=title%20title
    // https://calendar.google.com/calendar/render?action=TEMPLATE&dates=20260825T154500Z%2F20260825T160000Z&details=desc&location=location&text=title+title
    // https://calendar.google.com/calendar/render?action=TEMPLATE&dates=20260825%2F20260826&details=desc&location=location&text=title%20title
    const QUrlQuery query(url);

    Event event;
    event.setName(decodeGoogleCalendarValue(query, u"text"_s));
    event.setDescription(decodeGoogleCalendarValue(query, u"details"_s));

    if (const auto locationName = decodeGoogleCalendarValue(query, u"location"_s); !locationName.isEmpty()) {
        Place place;
        place.setName(locationName);
        event.setLocation(QVariant::fromValue(place));
    }

    if (const auto dates = query.queryItemValue(u"dates"_s, QUrl::FullyDecoded).split('/'_L1); dates.size() == 2) {
        event.setStartDate(parseGoogleCalendarDateTime(dates.at(0)));
        event.setEndDate(parseGoogleCalendarDateTime(dates.at(1)));
    }

    return event;
}

static Event eventFromMSCalendarUrl(const QUrl &url)
{
    // URL Examples
    // https://outlook.live.com/calendar/0/action/compose?allday=false&body=desc&enddt=2026-08-25T18%3A00%3A00&location=location&path=%2Fcalendar%2Faction%2Fcompose&rru=addevent&startdt=2026-08-25T17%3A45%3A00&subject=title%20title
    // https://outlook.live.com/calendar/0/action/compose?allday=true&body=desc&enddt=2026-08-26T18%3A00%3A00&location=location&path=%2Fcalendar%2Faction%2Fcompose&rru=addevent&startdt=2026-08-25T17%3A45%3A00&subject=title%20title
    // https://outlook.office.com/calendar/0/action/compose?allday=true&body=desc&enddt=2026-08-26T18%3A00%3A00&location=location&path=%2Fcalendar%2Faction%2Fcompose&rru=addevent&startdt=2026-08-25T17%3A45%3A00&subject=title%20title
    const QUrlQuery query(url);

    Event event;
    event.setName(query.queryItemValue(u"subject"_s, QUrl::FullyDecoded));
    event.setDescription(query.queryItemValue(u"body"_s, QUrl::FullyDecoded));

    if (const auto locationName = query.queryItemValue(u"location"_s, QUrl::FullyDecoded); !locationName.isEmpty()) {
        Place place;
        place.setName(locationName);
        event.setLocation(QVariant::fromValue(place));
    }

    if (const auto startdt = query.queryItemValue(u"startdt"_s, QUrl::FullyDecoded); !startdt.isEmpty()) {
        event.setStartDate(QDateTime::fromString(startdt, Qt::ISODate));
    }
    if (const auto enddt = query.queryItemValue(u"enddt"_s, QUrl::FullyDecoded); !enddt.isEmpty()) {
        event.setEndDate(QDateTime::fromString(enddt, Qt::ISODate));
    }

    return event;
}

static Event eventFromYahooCalendarUrl(const QUrl &url)
{
    // URL Example
    // https://calendar.yahoo.com/?desc=desc&dur=allday&et=20260826&in_loc=location&st=20260825&title=title%2520title&v=60
    // https://calendar.aol.com/?desc=desc&dur=allday&et=20260826&in_loc=location&st=20260825&title=title%2520title&v=60
    // https://calendar.yahoo.com/?desc=desc&dur=false&et=20260825T160000Z&in_loc=location&st=20260825T154500Z&title=title%2520title&v=60
    // https://calendar.aol.com/?desc=desc&dur=false&et=20260825T160000Z&in_loc=location&st=20260825T154500Z&title=title%2520title&v=60
    const QUrlQuery query(url);

    Event event;
    event.setName(query.queryItemValue(u"title"_s, QUrl::FullyDecoded));
    event.setDescription(query.queryItemValue(u"desc"_s, QUrl::FullyDecoded));

    if (const auto locationName = query.queryItemValue(u"in_loc"_s, QUrl::FullyDecoded); !locationName.isEmpty()) {
        Place place;
        place.setName(locationName);
        event.setLocation(QVariant::fromValue(place));
    }

    // Dates here are comparable with Google Calendar.
    if (const auto st = query.queryItemValue(u"st"_s, QUrl::FullyDecoded); !st.isEmpty()) {
        event.setStartDate(parseGoogleCalendarDateTime(st));
    }
    if (const auto et = query.queryItemValue(u"et"_s, QUrl::FullyDecoded); !et.isEmpty()) {
        event.setEndDate(parseGoogleCalendarDateTime(et));
    }

    //TODO: might compute end time with duration if et is not set

    return event;
}

std::optional<Event> CalendarLinkExtractor::eventFromUrl(const QUrl &url)
{
    if (url.host().endsWith("google.com"_L1) && (url.path().contains("/calendar/render"_L1) || url.path().contains("/calendar/event"_L1))) {
        return eventFromGoogleCalendarUrl(url);
    }
    if ((url.host().endsWith("live.com"_L1) || url.host().endsWith("office.com"_L1))
        && (url.path().contains("/calendar/0/action/compose"_L1) || url.path().contains("/calendar/0/deeplink/compose"_L1)))
    {
        return eventFromMSCalendarUrl(url);
    }
    if ((url.host().endsWith("yahoo.com"_L1) || url.host().endsWith("aol.com"_L1)) && url.path() == '/'_L1) {
        return eventFromYahooCalendarUrl(url);
    }

    return {};
}
