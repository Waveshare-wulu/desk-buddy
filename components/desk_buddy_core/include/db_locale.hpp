#pragma once

#include <cstdint>

namespace desk_buddy::i18n {

enum class Lang : uint8_t {
    ZH_CN = 0,
    EN_US = 1,
};

constexpr Lang languageFromSetting(uint8_t value)
{
    return value == static_cast<uint8_t>(Lang::EN_US) ? Lang::EN_US : Lang::ZH_CN;
}

struct Text {
    const char *zh;
    const char *en;

    constexpr const char *get(Lang lang) const
    {
        return lang == Lang::EN_US ? en : zh;
    }
};

}
