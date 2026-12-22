#include "db_fortune_engine.hpp"

namespace desk_buddy {

namespace {

constexpr struct {
    i18n::Text name;
    uint32_t rgb_hex;
} kLuckyColors[] = {
    {{"薄荷青", "Mint"}, 0x2EE6C5},
    {{"落日橘", "Sunset orange"}, 0xFF7A45},
    {{"松石绿", "Jade"}, 0x26C281},
    {{"晴空蓝", "Sky blue"}, 0x38BDF8},
    {{"香芋紫", "Taro purple"}, 0xA78BFA},
    {{"琥珀黄", "Amber"}, 0xFBBF24},
    {{"珊瑚粉", "Coral pink"}, 0xFB7185},
    {{"青柠绿", "Lime green"}, 0xA3E635},
    {{"冰川青", "Glacier teal"}, 0x22D3EE},
    {{"蜜桃粉", "Peach pink"}, 0xF472B6},
    {{"鎏金色", "Gold"}, 0xF59E0B},
    {{"电光蓝", "Electric blue"}, 0x60A5FA},
    {{"赤霞红", "Dusk red"}, 0xF87171},
    {{"抹茶绿", "Matcha green"}, 0x4ADE80},
    {{"星云紫", "Nebula purple"}, 0xC084FC},
    {{"奶霜白", "Cream white"}, 0xE2E8F0},
};

constexpr i18n::Text kYiPool[] = {
    {"准点下班", "Log off on time"},
    {"带薪喝水", "Take a water break"},
    {"点杯少糖奶茶", "Get bubble tea"},
    {"午休小睡二十分钟", "Take a lunch nap"},
    {"把桌面理顺一点", "Tidy your desk"},
    {"早点提交代码", "Commit early"},
    {"夸夸身边的搭子", "Compliment a coworker"},
    {"去窗边远眺一会", "Look out the window"},
    {"吃一顿热乎午饭", "Eat a hot lunch"},
    {"听两首轻松歌单", "Play a favorite song"},
    {"顺手备份重要文件", "Back up your files"},
    {"把大任务拆小再做", "Break up a big task"},
    {"果断拒绝无效会议", "Decline a needless meeting"},
    {"敲十下电子木鱼", "Tap the Wooden Fish"},
    {"下班去散步吹风", "Walk after work"},
    {"穿最舒服的鞋子", "Wear comfy shoes"},
    {"给眼睛放个小假", "Rest your eyes"},
    {"写点简短清晰的注释", "Write a clear note"},
    {"今天提前收工", "Call it a day early"},
    {"对自己宽容一点", "Go easy on yourself"},
    {"试试没吃过的新店", "Try a new lunch spot"},
    {"喝杯热茶提提神", "Make some tea"},
    {"把待办划掉三项", "Cross off three tasks"},
    {"保持微笑不内耗", "Let the little stuff go"},
    {"早睡半小时", "Go to bed early"},
    {"整理浏览器标签页", "Close a few tabs"},
    {"多走楼梯活动筋骨", "Take the stairs"},
    {"随手记录好点子", "Jot down a good idea"},
    {"用快捷键省力气", "Use a shortcut"},
    {"按时吃早饭", "Eat breakfast on time"},
    {"给自己买个小零食", "Get yourself a snack"},
    {"顺其自然不硬扛", "Let things play out"},
};

constexpr i18n::Text kJiPool[] = {
    {"主动揽活", "Taking on extra work"},
    {"下班前改大架构", "Last-minute refactors"},
    {"空腹喝冰美式", "Coffee on an empty stomach"},
    {"在群里秒回长消息", "Instant replies to long chats"},
    {"熬夜刷短视频", "Late-night scrolling"},
    {"忘记按保存键", "Forgetting to save"},
    {"跟需求文档较真", "Arguing over a spec"},
    {"连开三小时长会", "Three-hour meetings"},
    {"临近收工才查日志", "Checking logs at clock-out"},
    {"盲目自信不写测试", "Skipping the tests"},
    {"一边吃饭一边回邮件", "Email over lunch"},
    {"久坐不动三小时", "Sitting for three hours"},
    {"替别人的锅买单", "Taking someone else's blame"},
    {"过度精神内耗", "Overthinking"},
    {"周五傍晚直接上线", "Friday-night deploys"},
    {"把咖啡当水喝", "Living on coffee"},
    {"同时开五十个网页", "Opening fifty tabs"},
    {"情绪上头立刻回复", "Replying when angry"},
    {"为了小事反复纠结", "Sweating the small stuff"},
    {"不看天气出门不带伞", "Leaving without an umbrella"},
    {"憋着问题硬撑半天", "Staying stuck in silence"},
    {"忽略身体发出的困意", "Ignoring how tired you are"},
    {"临睡前想工作难题", "Thinking about work in bed"},
    {"盲目承诺紧迫排期", "Promising a tight deadline"},
    {"边走路边低头看屏", "Texting while walking"},
    {"跳过午饭硬扛下午", "Skipping lunch"},
    {"和抬杠的人辩输赢", "Winning pointless arguments"},
    {"忘记给设备充好电", "Forgetting to charge up"},
    {"把简单事情复杂化", "Making it complicated"},
    {"强迫自己保持完美", "Trying to be perfect"},
    {"一口气吃太撑", "Eating too much"},
    {"盯着倒计时干着急", "Watching the clock"},
};

constexpr i18n::Text kQuotePool[] = {
    {"今天风向偏顺，适合低调把活干完再漂亮溜走。", "Clear the queue, then make a graceful exit."},
    {"与其和自己较劲，不如先喝口水让大脑重启三秒。", "A glass of water is today's best reboot."},
    {"今天的隐藏成就：不动声色避开一个大坑。", "Today's achievement is quietly dodging a mess."},
    {"运势显示你今日手气在线，点外卖大概率不踩雷。", "The lunch pick might be unusually good today."},
    {"放慢半拍反而更准，别被别人的节奏带偏啦。", "Slow down a little and you'll hit your mark."},
    {"功德池水位充沛，遇到小插曲也能轻松化解。", "You have enough merit to handle a minor hiccup."},
    {"今日宜轻装上阵，把能推到明天的烦恼先放一放。", "Give tomorrow's worries back to tomorrow."},
    {"灵感往往躲在走神的那两分钟里，允许自己喘口气。", "Your best idea may show up while you're daydreaming."},
    {"今天你的耐心值偏高，适合收尾一件拖了很久的小事。", "It's a good day to finish that one small thing."},
    {"别怀疑，准点合上电脑那一刻你就是全场主角。", "At clock-out, you're the main character."},
    {"小确幸正在路上，可能是一杯好喝的饮品或提前结束的会。", "Something nice is coming. Maybe a meeting will end early."},
    {"今天不需要证明什么，安稳度过就已经赢过九成人。", "A quiet day is a win in its own right."},
    {"遇到卡壳先站起来活动两分钟，回来一眼就能看出破绽。", "Stuck? Take a short walk and look at it again."},
    {"今日能量守恒：少生一次气，多攒十分钟好心情。", "Save your energy for something that deserves it."},
    {"你的桌面搭子提醒你：坐姿端正，但心态可以躺平。", "Your desk buddy says sit up and take it easy."},
    {"好消息也许不大，但足够把今天点亮一点点。", "Even a little good news can brighten the day."},
    {"别把力气花在焦虑上，留给下班后的自由时间吧。", "Save some energy for your evening."},
    {"今天适合做减法，删掉一件没必要的事立刻清爽。", "Drop one unnecessary thing from the list today."},
    {"保持一点幽默感，连平平无奇的周三也能过出花样。", "Even a regular Wednesday deserves a good joke."},
    {"你已经在稳步前进，不必每一步都跑得气喘吁吁。", "You're making progress at your own pace."},
    {"今日防抖模式已开启，小小波动根本晃不动你的好心态。", "A little wobble won't spoil a good day."},
    {"先照顾好自己的胃，很多难题吃完饭就自动变小了。", "Most problems look smaller after lunch."},
    {"今天适合听从直觉，复杂的事交给简单的方法。", "Trust your gut on the next small decision."},
    {"如果觉得累了，就让电子木鱼替你念两声清净。", "Give the Wooden Fish a tap and take a breath."},
    {"星象说你今天自带护盾，琐碎麻烦通通弹开。", "Today's little annoyances can bounce right off."},
    {"别急着冲刺，把节奏调到最舒服的巡航速度。", "Find a pace you can keep all day."},
    {"今日关键词是松弛感，越从容越容易把事情办漂亮。", "Make it easy on yourself and see what gets done."},
    {"把手头最容易的一步先做完，剩下的就会顺理成章。", "Start with the easiest step. The rest can follow."},
    {"今天的阳光和晚风都免费，记得抽空去领一份。", "Step outside when you get a moment."},
    {"摸鱼不是摆烂，是为了下一段冲刺留足电量。", "The next sprint can wait while you recharge."},
    {"偶尔当一条快乐咸鱼，也比焦糊的卷王香得多。", "A calm day beats a burnt-out afternoon."},
    {"愿你今日代码零报错，消息少打扰，准点笑哈哈。", "May your build pass and your notifications stay quiet."},
    {"把期待值放轻松，生活反而容易塞给你一颗糖。", "Leave a little room for a pleasant surprise."},
    {"今天的好运藏在细节里，多留意身边的小惊喜。", "Today's luck is hiding in the little things."},
    {"能用两句话说清的事，今天就别写八百字长文。", "Two good sentences will do."},
    {"别和困意对抗太久，小憩片刻效率直接翻倍。", "A short nap might be your most productive move."},
};

constexpr i18n::Text kStarTitles[5] = {
    {"低调潜行鱼", "Quiet break"},
    {"稳健带薪鱼", "Steady pace"},
    {"自在逍遥鱼", "Easy afternoon"},
    {"锦鲤附体鱼", "Lucky streak"},
    {"天选摸鱼王", "Break champion"},
};

constexpr int kColorCount = static_cast<int>(sizeof(kLuckyColors) / sizeof(kLuckyColors[0]));
constexpr int kYiCount = static_cast<int>(sizeof(kYiPool) / sizeof(kYiPool[0]));
constexpr int kJiCount = static_cast<int>(sizeof(kJiPool) / sizeof(kJiPool[0]));
constexpr int kQuoteCount = static_cast<int>(sizeof(kQuotePool) / sizeof(kQuotePool[0]));

uint32_t splitmix32(uint32_t x)
{
    x += 0x9E3779B9u;
    x = (x ^ (x >> 16)) * 0x85EBCA6Bu;
    x = (x ^ (x >> 13)) * 0xC2B2AE35u;
    return x ^ (x >> 16);
}

}

DailyFortune FortuneEngine::generate(int year, int month, int day, bool time_valid, uint32_t fallback_seed,
                                      i18n::Lang language)
{
    DailyFortune res{};
    res.time_valid = time_valid;
    res.year = time_valid ? year : 0;
    res.month = time_valid ? month : 0;
    res.day = time_valid ? day : 0;

    uint32_t base_key = 0;
    if (time_valid) {
        base_key = static_cast<uint32_t>(year * 10000 + month * 100 + day) ^ 0x5A3C96E1u;
    } else {
        base_key = (fallback_seed ? fallback_seed : 0x20260101u) ^ 0xA55A1357u;
    }

    const uint32_t h1 = splitmix32(base_key + 1u);
    const uint32_t h2 = splitmix32(base_key + 17u);
    const uint32_t h3 = splitmix32(base_key + 53u);
    const uint32_t h4 = splitmix32(base_key + 97u);
    const uint32_t h5 = splitmix32(base_key + 149u);

    static constexpr int kStarDist[10] = {1, 2, 3, 3, 4, 4, 4, 5, 5, 5};
    res.slacking_stars = kStarDist[h1 % 10u];
    res.level_title = kStarTitles[res.slacking_stars - 1].get(language);

    const auto &color = kLuckyColors[h2 % static_cast<uint32_t>(kColorCount)];
    res.lucky_color = {color.name.get(language), color.rgb_hex};
    res.yi_text = kYiPool[h3 % static_cast<uint32_t>(kYiCount)].get(language);
    res.ji_text = kJiPool[h4 % static_cast<uint32_t>(kJiCount)].get(language);
    res.quote = kQuotePool[h5 % static_cast<uint32_t>(kQuoteCount)].get(language);

    return res;
}

int FortuneEngine::getYiPoolSize() { return kYiCount; }
int FortuneEngine::getJiPoolSize() { return kJiCount; }
int FortuneEngine::getQuotePoolSize() { return kQuoteCount; }
int FortuneEngine::getColorPoolSize() { return kColorCount; }

}
