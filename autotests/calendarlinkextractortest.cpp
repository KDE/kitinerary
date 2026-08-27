/*
    SPDX-FileCopyrightText: 2026 David Pilarčík <meow@charliecat.space>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "../src/lib/calendarlinkextractor.cpp"

#include <KItinerary/Place>

#include <QObject>
#include <QTest>
#include <QTimeZone>
#include <QUrl>

using namespace KItinerary;
using namespace Qt::StringLiterals;

class CalendarLinkExtractorTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    static void initTestCase()
    {
        qputenv("TZ", "UTC");
    }

    static void testEventFromUrl_data()
    {
        QTest::addColumn<QString>("url");
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("description");
        QTest::addColumn<QString>("location");
        QTest::addColumn<QDateTime>("startDate");
        QTest::addColumn<QDateTime>("endDate");

        QTest::newRow("google timed")
            << u"https://calendar.google.com/calendar/render?action=TEMPLATE&dates=20260825T154500Z%2F20260825T160000Z&details=desc&location=location&text=title+title"_s
            << u"title title"_s << u"desc"_s << u"location"_s << QDateTime({2026, 8, 25}, {15, 45}, QTimeZone::UTC) << QDateTime({2026, 8, 25}, {16, 0}, QTimeZone::UTC);

        QTest::newRow("google no ssl")
            << u"http://calendar.google.com/calendar/render?action=TEMPLATE&dates=20260825T154500Z%2F20260825T160000Z&details=desc&location=location&text=title%20title"_s
            << u"title title"_s << u"desc"_s << u"location"_s << QDateTime({2026, 8, 25}, {15, 45}, QTimeZone::UTC) << QDateTime({2026, 8, 25}, {16, 0}, QTimeZone::UTC);

        QTest::newRow("google all-day")
            << u"https://calendar.google.com/calendar/render?action=TEMPLATE&dates=20260825%2F20260826&details=desc&location=location&text=title%20title"_s
            << u"title title"_s << u"desc"_s << u"location"_s << QDateTime({2026, 8, 25}, {0, 0}) << QDateTime({2026, 8, 26}, {0, 0});

        QTest::newRow("outlook live")
            << u"https://outlook.live.com/calendar/0/action/compose?allday=false&body=desc&enddt=2026-08-25T18%3A00%3A00&location=location&path=%2Fcalendar%2Faction%2Fcompose&rru=addevent&startdt=2026-08-25T17%3A45%3A00&subject=title%20title"_s
            << u"title title"_s << u"desc"_s << u"location"_s << QDateTime({2026, 8, 25}, {17, 45}) << QDateTime({2026, 8, 25}, {18, 0});

        QTest::newRow("outlook office")
            << u"https://outlook.office.com/calendar/0/action/compose?allday=true&body=desc&enddt=2026-08-26T18%3A00%3A00&location=location&path=%2Fcalendar%2Faction%2Fcompose&rru=addevent&startdt=2026-08-25T17%3A45%3A00&subject=title%20title"_s
            << u"title title"_s << u"desc"_s << u"location"_s << QDateTime({2026, 8, 25}, {17, 45}) << QDateTime({2026, 8, 26}, {18, 0});

        QTest::newRow("outlook deeplink")
            << u"https://outlook.live.com/calendar/0/deeplink/compose?allday=false&body=desc&enddt=2026-08-25T18%3A00%3A00&location=location&path=%2Fcalendar%2Fdeeplink%2Fcompose&rru=addevent&startdt=2026-08-25T17%3A45%3A00&subject=title%20title"_s
            << u"title title"_s << u"desc"_s << u"location"_s << QDateTime({2026, 8, 25}, {17, 45}) << QDateTime({2026, 8, 25}, {18, 0});

        QTest::newRow("yahoo timed")
            << u"https://calendar.yahoo.com/?desc=desc&dur=false&et=20260825T160000Z&in_loc=location&st=20260825T154500Z&title=title%2520title&v=60"_s
            << u"title%20title"_s << u"desc"_s << u"location"_s << QDateTime({2026, 8, 25}, {15, 45}, QTimeZone::UTC) << QDateTime({2026, 8, 25}, {16, 0}, QTimeZone::UTC);

        QTest::newRow("yahoo all-day")
            << u"https://calendar.yahoo.com/?desc=desc&dur=allday&et=20260826&in_loc=location&st=20260825&title=title%2520title&v=60"_s
            << u"title%20title"_s << u"desc"_s << u"location"_s << QDateTime({2026, 8, 25}, {0, 0}) << QDateTime({2026, 8, 26}, {0, 0});

        QTest::newRow("aol timed")
            << u"https://calendar.aol.com/?desc=desc&dur=false&et=20260825T160000Z&in_loc=location&st=20260825T154500Z&title=title%2520title&v=60"_s
            << u"title%20title"_s << u"desc"_s << u"location"_s << QDateTime({2026, 8, 25}, {15, 45}, QTimeZone::UTC) << QDateTime({2026, 8, 25}, {16, 0}, QTimeZone::UTC);
    }

    static void testEventFromUrl()
    {
        QFETCH(QString, url);
        QFETCH(QString, name);
        QFETCH(QString, description);
        QFETCH(QString, location);
        QFETCH(QDateTime, startDate);
        QFETCH(QDateTime, endDate);

        const auto event = CalendarLinkExtractor::eventFromUrl(QUrl(url));
        QVERIFY(event);
        QCOMPARE((*event).name(), name);
        QCOMPARE((*event).description(), description);
        QCOMPARE((*event).location().value<Place>().name(), location);
        QCOMPARE((*event).startDate(), startDate);
        QCOMPARE((*event).endDate(), endDate);
    }

    static void testEventFromUrlNegative_data()
    {
        QTest::addColumn<QString>("url");

        QTest::newRow("empty") << QString();
        QTest::newRow("unrecognized") << u"https://example.com/calendar"_s;
    }

    static void testEventFromUrlNegative()
    {
        QFETCH(QString, url);
        QVERIFY(!CalendarLinkExtractor::eventFromUrl(QUrl(url)));
    }
};

QTEST_GUILESS_MAIN(CalendarLinkExtractorTest)

#include "calendarlinkextractortest.moc"
