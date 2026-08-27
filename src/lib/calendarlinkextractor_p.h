/*
    SPDX-FileCopyrightText: 2026 David Pilarčík <meow@charliecat.space>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#pragma once

#include <KItinerary/Event>

#include <optional>

class QUrl;

namespace KItinerary {

/** Utility functions for parsing "Add to Calendar" links (e.g. Google Calendar
 *  render URLs) as found in confirmation emails.
 *
 *  @since 27.04
 */
namespace CalendarLinkExtractor
{
    /** Parses an Event from a supported "Add to Calendar" URL. */
    [[nodiscard]] std::optional<Event> eventFromUrl(const QUrl &url);
}

}
