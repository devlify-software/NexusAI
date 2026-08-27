#include "nexus/core/reminders/Reminder.hpp"

#include <cstdio>

namespace nexus::core::reminders {

namespace {
// Howard Hinnant's civil-to-days algorithm — portable, no timezone/locale
// dependency (unlike timegm(), which is POSIX-only, or std::mktime(),
// which is local-time-only). Returns days since 1970-01-01, valid for any
// proleptic-Gregorian year.
constexpr std::int64_t daysFromCivil(int y, unsigned m, unsigned d) {
    y -= m <= 2;
    const int era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const int mi = static_cast<int>(m);
    const unsigned doy = static_cast<unsigned>((153 * (mi + (mi > 2 ? -3 : 9)) + 2) / 5 + static_cast<int>(d) - 1);
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097LL + static_cast<std::int64_t>(doe) - 719468;
}
} // namespace

std::optional<std::int64_t> parseIso8601Utc(const std::string& text) {
    int year = 0, month = 0, day = 0, hour = 0, minute = 0, second = 0;
    const int matched =
        std::sscanf(text.c_str(), "%d-%d-%dT%d:%d:%d", &year, &month, &day, &hour, &minute, &second);
    if (matched != 6) return std::nullopt;
    if (month < 1 || month > 12 || day < 1 || day > 31 || hour < 0 || hour > 23 || minute < 0 ||
        minute > 59 || second < 0 || second > 60) {
        return std::nullopt;
    }

    const std::int64_t days = daysFromCivil(year, static_cast<unsigned>(month), static_cast<unsigned>(day));
    const std::int64_t seconds = days * 86400 + hour * 3600 + minute * 60 + second;
    return seconds * 1000;
}

std::string recurrenceToString(RecurrenceType type) {
    switch (type) {
        case RecurrenceType::Daily: return "daily";
        case RecurrenceType::Weekly: return "weekly";
        case RecurrenceType::Monthly: return "monthly";
        case RecurrenceType::None:
        default: return "none";
    }
}

RecurrenceType recurrenceFromString(const std::string& value) {
    if (value == "daily") return RecurrenceType::Daily;
    if (value == "weekly") return RecurrenceType::Weekly;
    if (value == "monthly") return RecurrenceType::Monthly;
    return RecurrenceType::None;
}

} // namespace nexus::core::reminders
