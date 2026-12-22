#include "clock_service.hpp"
#include "ui/i18n/db_i18n.hpp"

#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <sys/time.h>
#include "esp_log.h"

namespace desk_buddy {

using i18n::tr;

namespace {
constexpr const char *TAG = "DB:Clock";
constexpr uint8_t kPcf85063Addr = 0x51;
constexpr uint8_t kRegSeconds = 0x04;
constexpr int kI2cTimeoutMs = 100;
constexpr int kRtcOffsetSeconds = 8 * 60 * 60;

uint8_t bcdToDec(uint8_t bcd)
{
    return static_cast<uint8_t>(((bcd >> 4) * 10) + (bcd & 0x0F));
}

uint8_t decToBcd(uint8_t dec)
{
    return static_cast<uint8_t>(((dec / 10) << 4) | (dec % 10));
}

bool validCalendarFields(const DateTime &date)
{
    return date.month >= 1 && date.month <= 12 &&
           date.day >= 1 && date.day <= ClockService::daysInMonth(date.year, date.month) &&
           date.hour >= 0 && date.hour <= 23 &&
           date.minute >= 0 && date.minute <= 59 &&
           date.second >= 0 && date.second <= 59;
}

time_t epochAtOffset(const DateTime &dt, int offsetSeconds)
{
    struct tm rtc{};
    rtc.tm_year = dt.year - 1900;
    rtc.tm_mon = dt.month - 1;
    rtc.tm_mday = dt.day;
    rtc.tm_hour = dt.hour;
    rtc.tm_min = dt.minute;
    rtc.tm_sec = dt.second;
    return timegm(&rtc) - offsetSeconds;
}

bool inRtcRange(time_t epoch)
{
    static const time_t first = epochAtOffset({.year = 2024}, ClockService::kMaxUtcOffset * 60);
    static const time_t end = epochAtOffset({.year = 2100}, kRtcOffsetSeconds);
    return epoch >= first && epoch < end;
}

bool syncSystemClock(time_t epoch)
{
    const struct timeval tv = {.tv_sec = epoch, .tv_usec = 0};
    return epoch > 0 && settimeofday(&tv, nullptr) == 0;
}

}

ClockService &ClockService::instance()
{
    static ClockService s_inst;
    return s_inst;
}

bool ClockService::applyUtcOffset(int minutes)
{
    if (minutes < kMinUtcOffset || minutes > kMaxUtcOffset || minutes % kUtcOffsetStep != 0) {
        return false;
    }
    char zone[16];
    const int magnitude = std::abs(minutes);
    std::snprintf(zone, sizeof(zone), "UTC%c%02d:%02d", minutes < 0 ? '+' : '-', magnitude / 60, magnitude % 60);
    if (setenv("TZ", zone, 1) != 0) {
        return false;
    }
    tzset();
    _utc_offset_minutes = minutes;
    ESP_LOGI(TAG, "Local UTC offset: %d minutes", minutes);
    return true;
}

bool ClockService::init(i2c_master_bus_handle_t i2c_bus, int utc_offset_minutes)
{
    if (!applyUtcOffset(utc_offset_minutes) && !applyUtcOffset(kDefaultUtcOffset)) {
        ESP_LOGE(TAG, "Unable to set time zone");
        return false;
    }

    if (i2c_bus == nullptr) {
        ESP_LOGW(TAG, "I2C bus handle is NULL, running without hardware RTC");
        return false;
    }

    i2c_device_config_t dev_cfg = {};
    dev_cfg.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dev_cfg.device_address = kPcf85063Addr;
    dev_cfg.scl_speed_hz = 400000;

    if (i2c_master_bus_add_device(i2c_bus, &dev_cfg, &_rtc_dev) != ESP_OK) {
        ESP_LOGW(TAG, "Failed to attach PCF85063A on I2C");
        return false;
    }

    DateTime dt{};
    if (readRtc(dt)) {
        _rtc_present = true;
        if (dt.valid && syncSystemClock(epochAtOffset(dt, kRtcOffsetSeconds))) {
            _time_valid = true;
            ESP_LOGI(TAG, "RTC time loaded: %04d-%02d-%02d %02d:%02d:%02d",
                     dt.year, dt.month, dt.day, dt.hour, dt.minute, dt.second);
        } else {
            _time_valid = false;
            ESP_LOGW(TAG, "Could not initialize system time from PCF85063A");
        }
        return true;
    }

    ESP_LOGW(TAG, "PCF85063A did not respond at 0x51");
    return false;
}

bool ClockService::readRtc(DateTime &out)
{
    if (!_rtc_dev) {
        return false;
    }
    uint8_t reg = kRegSeconds;
    uint8_t raw[7] = {};
    esp_err_t err = i2c_master_transmit_receive(_rtc_dev, &reg, 1, raw, sizeof(raw), kI2cTimeoutMs);
    if (err != ESP_OK) {
        return false;
    }

    const bool os_stopped = (raw[0] & 0x80) != 0;
    out.second = bcdToDec(raw[0] & 0x7F);
    out.minute = bcdToDec(raw[1] & 0x7F);
    out.hour = bcdToDec(raw[2] & 0x3F);
    out.day = bcdToDec(raw[3] & 0x3F);
    out.weekday = raw[4] & 0x07;
    out.month = bcdToDec(raw[5] & 0x1F);
    out.year = 2000 + bcdToDec(raw[6]);

    out.valid = !os_stopped &&
                out.year >= 2023 && out.year <= 2099 &&
                validCalendarFields(out) &&
                inRtcRange(epochAtOffset(out, kRtcOffsetSeconds));

    return true;
}

bool ClockService::writeRtc(const DateTime &dt)
{
    if (!_rtc_dev) {
        return false;
    }
    uint8_t buf[8] = {};
    buf[0] = kRegSeconds;
    buf[1] = decToBcd(static_cast<uint8_t>(dt.second)) & 0x7F;
    buf[2] = decToBcd(static_cast<uint8_t>(dt.minute));
    buf[3] = decToBcd(static_cast<uint8_t>(dt.hour));
    buf[4] = decToBcd(static_cast<uint8_t>(dt.day));
    buf[5] = static_cast<uint8_t>(dt.weekday & 0x07);
    buf[6] = decToBcd(static_cast<uint8_t>(dt.month));
    buf[7] = decToBcd(static_cast<uint8_t>(dt.year - 2000));

    esp_err_t err = i2c_master_transmit(_rtc_dev, buf, sizeof(buf), kI2cTimeoutMs);
    return err == ESP_OK;
}

bool ClockService::canStoreLocalTime(const DateTime &date)
{
    return date.year >= 2024 && date.year <= 2099 && validCalendarFields(date) &&
           inRtcRange(epochAtOffset(date, instance().utcOffsetMinutes() * 60));
}

bool ClockService::setEpoch(time_t epoch)
{
    if (!inRtcRange(epoch)) {
        return false;
    }
    const time_t rtc_epoch = epoch + kRtcOffsetSeconds;
    struct tm rtc{};
    if (!gmtime_r(&rtc_epoch, &rtc)) {
        return false;
    }
    const DateTime dt{
        .year = rtc.tm_year + 1900, .month = rtc.tm_mon + 1, .day = rtc.tm_mday,
        .hour = rtc.tm_hour, .minute = rtc.tm_min, .second = rtc.tm_sec,
        .weekday = rtc.tm_wday, .valid = true,
    };
    if (!writeRtc(dt) || !syncSystemClock(epoch)) {
        ESP_LOGW(TAG, "Could not update the RTC and system clock");
        return false;
    }
    _rtc_present = true;
    _time_valid = true;
    return true;
}

DateTime ClockService::getNow() const
{
    DateTime dt{};
    time_t now = 0;
    struct tm ti = {};
    dt.valid = isTimeValid();
    time(&now);
    if (dt.valid) {
        localtime_r(&now, &ti);
        dt.year = ti.tm_year + 1900;
        dt.month = ti.tm_mon + 1;
        dt.day = ti.tm_mday;
        dt.hour = ti.tm_hour;
        dt.minute = ti.tm_min;
        dt.second = ti.tm_sec;
        dt.weekday = ti.tm_wday;
    } else {
        gmtime_r(&now, &ti);
        dt.year = 2026;
        dt.month = 1;
        dt.day = 1;
        dt.hour = ti.tm_hour;
        dt.minute = ti.tm_min;
        dt.second = ti.tm_sec;
        dt.weekday = ti.tm_wday;
    }
    return dt;
}

const char *ClockService::weekdayLabel(int weekday)
{
    static constexpr i18n::Text kWeekdays[7] = {
        {"周日", "Sun"}, {"周一", "Mon"}, {"周二", "Tue"}, {"周三", "Wed"}, {"周四", "Thu"}, {"周五", "Fri"}, {"周六", "Sat"}
    };
    if (weekday < 0 || weekday > 6) {
        return tr("未知", "Unknown");
    }
    return tr(kWeekdays[weekday]);
}

int ClockService::daysInMonth(int year, int month)
{
    static constexpr int kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12) {
        return 31;
    }
    if (month == 2) {
        const bool leap = ((year % 4 == 0) && (year % 100 != 0)) || (year % 400 == 0);
        return leap ? 29 : 28;
    }
    return kDays[month - 1];
}

}
