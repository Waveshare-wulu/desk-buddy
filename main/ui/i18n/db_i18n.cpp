#include "db_i18n.hpp"
#include <cstddef>

namespace desk_buddy::i18n {

namespace {

Lang g_lang = Lang::ZH_CN;

constexpr Text kStrings[] = {
    {"随机实验室", "Random Lab"},
    {"电子木鱼", "Wooden Fish"},
    {"今日运势", "Daily Fortune"},
    {"2048", "2048"},
    {"亲戚计算器", "Family Terms"},
    {"时间工具", "Time Tools"},
    {"系统设置", "Settings"},

    {"返回", "Back"},
    {"设置", "Settings"},
    {"重置", "Reset"},
    {"开始", "Start"},
    {"暂停", "Pause"},
    {"继续", "Resume"},
    {"撤销", "Undo"},
    {"清空", "Clear"},
    {"保存", "Save"},
    {"确认", "Confirm"},
    {"取消", "Cancel"},

    {"未校时 · 点击设置", "Set the clock"},
    {"点击换一句", "Tap for a new line"},
    {"设置", "Settings"},
    {"仅供娱乐 · 开心摸鱼", "For fun only"},
    {"点击或摇一摇触发", "Tap or shake"},
    {"音效开", "Sound on"},
    {"已静音", "Muted"},
};
static_assert(sizeof(kStrings) / sizeof(kStrings[0]) == static_cast<size_t>(StrId::MAX_COUNT));

}

void setLanguage(Lang lang)
{
    g_lang = lang;
}

Lang getLanguage()
{
    return g_lang;
}

const char *tr(Text text)
{
    return text.get(g_lang);
}

const char *tr(StrId id)
{
    const auto idx = static_cast<size_t>(id);
    if (idx >= static_cast<size_t>(StrId::MAX_COUNT)) {
        return "";
    }
    return tr(kStrings[idx]);
}

}
