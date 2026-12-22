#pragma once

#include <atomic>
#include <cstdint>
#include <ctime>
#include "driver/i2c_master.h"

namespace desk_buddy {

struct DateTime {
    int year = 2026;
    int month = 1;
    int day = 1;
    int hour = 0;
    int minute = 0;
    int second = 0;
    int weekday = 0;
    bool valid = false;
};

class ClockService {
public:
    static constexpr int kMinUtcOffset = -12 * 60;
    static constexpr int kMaxUtcOffset = 14 * 60;
    static constexpr int kDefaultUtcOffset = 8 * 60;
    static constexpr int kUtcOffsetStep = 15;

    static ClockService &instance();

    bool init(i2c_master_bus_handle_t i2c_bus, int utc_offset_minutes);
    int utcOffsetMinutes() const { return _utc_offset_minutes; }
    bool applyUtcOffset(int minutes);

    bool isTimeValid() const { return _time_valid.load(); }
    bool isRtcPresent() const { return _rtc_present.load(); }

    DateTime getNow() const;
    static bool canStoreLocalTime(const DateTime &date);
    bool setEpoch(time_t epoch);

    static const char *weekdayLabel(int weekday);
    static int daysInMonth(int year, int month);

private:
    ClockService() = default;
    bool readRtc(DateTime &out);
    bool writeRtc(const DateTime &dt);

    int _utc_offset_minutes = kDefaultUtcOffset;
    i2c_master_dev_handle_t _rtc_dev = nullptr;
    std::atomic<bool> _rtc_present{false};
    std::atomic<bool> _time_valid{false};
};

}
