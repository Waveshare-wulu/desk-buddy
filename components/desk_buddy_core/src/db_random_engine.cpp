#include "db_random_engine.hpp"

#include <algorithm>
#include <utility>

namespace desk_buddy {

namespace {

struct LocalizedFood {
    FoodItem zh;
    FoodItem en;

    constexpr LocalizedFood(i18n::Text name, i18n::Text tag, FoodCategory category)
        : zh{name.zh, tag.zh, category}, en{name.en, tag.en, category}
    {
    }

    const FoodItem &get(i18n::Lang language) const
    {
        return language == i18n::Lang::EN_US ? en : zh;
    }
};

constexpr LocalizedFood kBuiltinFoods[] = {
    {{"黄焖鸡米饭", "Braised chicken & rice"}, {"中餐", "Chinese"}, FoodCategory::CHINESE_MEAL},
    {{"隆江猪脚饭", "Braised pork & rice"}, {"中餐", "Chinese"}, FoodCategory::CHINESE_MEAL},
    {{"鱼香肉丝盖饭", "Garlic pork rice bowl"}, {"中餐", "Chinese"}, FoodCategory::CHINESE_MEAL},
    {{"宫保鸡丁饭", "Kung pao chicken"}, {"中餐", "Chinese"}, FoodCategory::CHINESE_MEAL},
    {{"番茄炒蛋盖饭", "Tomato & egg rice"}, {"中餐", "Chinese"}, FoodCategory::CHINESE_MEAL},
    {{"辣椒炒肉", "Chili pork stir-fry"}, {"湘菜", "Hunan"}, FoodCategory::CHINESE_MEAL},
    {{"煲仔饭", "Clay pot rice"}, {"粤式", "Cantonese"}, FoodCategory::CHINESE_MEAL},
    {{"烧腊双拼饭", "Cantonese roast meats"}, {"粤式", "Cantonese"}, FoodCategory::CHINESE_MEAL},
    {{"水煮肉片", "Sichuan poached pork"}, {"川菜", "Sichuan"}, FoodCategory::CHINESE_MEAL},
    {{"麻婆豆腐拌饭", "Mapo tofu & rice"}, {"川菜", "Sichuan"}, FoodCategory::CHINESE_MEAL},
    {{"酸菜鱼", "Fish & pickled greens"}, {"热菜", "Hot meal"}, FoodCategory::CHINESE_MEAL},
    {{"石锅拌饭", "Stone bowl bibimbap"}, {"热饭", "Rice bowl"}, FoodCategory::CHINESE_MEAL},
    {{"咖喱鸡排饭", "Chicken katsu curry"}, {"简餐", "Quick meal"}, FoodCategory::CHINESE_MEAL},
    {{"卤肉饭", "Taiwanese pork rice"}, {"台式", "Taiwanese"}, FoodCategory::CHINESE_MEAL},
    {{"烤肉拌饭", "Grilled beef bowl"}, {"热饭", "Rice bowl"}, FoodCategory::CHINESE_MEAL},
    {{"自选称重麻辣烫", "Spicy hot pot"}, {"热汤", "Soup"}, FoodCategory::CHINESE_MEAL},
    {{"兰州牛肉面", "Lanzhou beef noodles"}, {"面食", "Noodles & dumplings"}, FoodCategory::NOODLES},
    {{"重庆小面", "Chongqing noodles"}, {"面食", "Noodles & dumplings"}, FoodCategory::NOODLES},
    {{"红烧牛肉面", "Braised beef noodles"}, {"面食", "Noodles & dumplings"}, FoodCategory::NOODLES},
    {{"武汉热干面", "Sesame noodles"}, {"拌面", "Mixed noodles"}, FoodCategory::NOODLES},
    {{"葱油拌面", "Scallion oil noodles"}, {"拌面", "Mixed noodles"}, FoodCategory::NOODLES},
    {{"老北京炸酱面", "Beijing bean noodles"}, {"面食", "Noodles & dumplings"}, FoodCategory::NOODLES},
    {{"柳州螺蛳粉", "Miso ramen"}, {"嗦粉", "Noodles"}, FoodCategory::NOODLES},
    {{"云南过桥米线", "Rice noodle soup"}, {"米线", "Rice noodles"}, FoodCategory::NOODLES},
    {{"桂林卤菜粉", "Pad Thai"}, {"嗦粉", "Noodles"}, FoodCategory::NOODLES},
    {{"鲜肉小馄饨", "Wonton soup"}, {"面食", "Noodles & dumplings"}, FoodCategory::NOODLES},
    {{"手工水饺", "Pork dumplings"}, {"面食", "Noodles & dumplings"}, FoodCategory::NOODLES},
    {{"油泼扯面", "Chili oil noodles"}, {"面食", "Noodles & dumplings"}, FoodCategory::NOODLES},
    {{"香辣鸡腿堡套餐", "Spicy chicken sandwich"}, {"快餐", "Quick meal"}, FoodCategory::FAST_FOOD},
    {{"照烧鸡腿饭", "Teriyaki chicken bowl"}, {"快餐", "Quick meal"}, FoodCategory::FAST_FOOD},
    {{"牛肉卷配冰美式", "Beef wrap"}, {"轻食", "Light meal"}, FoodCategory::FAST_FOOD},
    {{"鸡胸肉能量碗", "Chicken grain bowl"}, {"轻食", "Light meal"}, FoodCategory::FAST_FOOD},
    {{"金枪鱼三明治", "Tuna sandwich"}, {"轻食", "Light meal"}, FoodCategory::FAST_FOOD},
    {{"意式肉酱面", "Spaghetti bolognese"}, {"西式", "Western"}, FoodCategory::FAST_FOOD},
    {{"榴莲薄底披萨", "Margherita pizza"}, {"西式", "Western"}, FoodCategory::FAST_FOOD},
    {{"鲜虾滑蛋饭", "Chicken Caesar salad"}, {"简餐", "Quick meal"}, FoodCategory::FAST_FOOD},
    {{"日式肥牛饭", "Japanese beef bowl"}, {"简餐", "Quick meal"}, FoodCategory::FAST_FOOD},
    {{"寿喜锅单人餐", "Tomato soup & toast"}, {"简餐", "Quick meal"}, FoodCategory::FAST_FOOD},
    {{"肉夹馍配凉皮", "Roujiamo sandwich"}, {"小吃", "Snack"}, FoodCategory::SNACK},
    {{"杂粮煎饼果子", "Jianbing crepe"}, {"小吃", "Snack"}, FoodCategory::SNACK},
    {{"生煎包配牛肉汤", "Pan-fried pork buns"}, {"小吃", "Snack"}, FoodCategory::SNACK},
    {{"关东煮全家桶", "Grilled cheese"}, {"小吃", "Snack"}, FoodCategory::SNACK},
    {{"烤冷面加烤肠", "Chips & salsa"}, {"小吃", "Snack"}, FoodCategory::SNACK},
    {{"脆皮炸鸡配可乐", "Fried chicken"}, {"解馋", "Snack"}, FoodCategory::SNACK},
    {{"铁板鱿鱼配炒粉", "Fries & aioli"}, {"夜宵", "Late bite"}, FoodCategory::SNACK},
    {{"章鱼小丸子", "Takoyaki"}, {"小吃", "Snack"}, FoodCategory::SNACK},
    {{"锅贴配小米粥", "Potstickers"}, {"小吃", "Snack"}, FoodCategory::SNACK},
    {{"钵钵鸡配冰粉", "Hummus & pita"}, {"小吃", "Snack"}, FoodCategory::SNACK},
};

constexpr i18n::Text kAnswers[] = {
    {"闭眼冲，别回头", "Go for it. Keep moving."},
    {"先喝口水再决定", "Have a sip of water first."},
    {"今天不适合卷", "No need to overachieve today."},
    {"直觉早就告诉你了", "Your gut already knows."},
    {"拖一拖说不定就好了", "Give it a little time."},
    {"可以，但别抱太大期待", "Yes, with modest expectations."},
    {"换个思路会更顺", "Try a different angle."},
    {"大胆点，没人盯着你", "Go ahead. No one's watching."},
    {"再等五分钟看看", "Give it five more minutes."},
    {"不如先吃顿好的", "Maybe get lunch first."},
    {"答案是肯定的", "That's a yes."},
    {"先别急着答应", "Hold off on saying yes."},
    {"这事稳得像定海神针", "Looks like a safe bet."},
    {"听起来不太靠谱", "That sounds a little shaky."},
    {"交给明天的自己吧", "Let tomorrow-you handle it."},
    {"现在就是最好时机", "Now's a good time."},
    {"退一步海阔天空", "Take a step back."},
    {"别问了，去干就完了", "You know what to do."},
    {"小心有隐藏彩蛋", "There might be a surprise."},
    {"顺其自然反而最香", "See how it plays out."},
    {"建议立刻执行", "Go ahead and do it."},
    {"先睡一觉再说", "Sleep on it."},
    {"你会感谢今天的克制", "You'll be glad you waited."},
    {"试试看，成本很低", "It's worth a small try."},
    {"把预期调低一半刚刚好", "Keep your expectations low."},
    {"别纠结，选第一个", "Pick the first one."},
    {"选第二个更惊喜", "The second one has potential."},
    {"先摸三分钟鱼冷静下", "Take a three-minute break."},
    {"找个搭子一起做", "Find a buddy to do it with."},
    {"低调推进，别声张", "Make a quiet start."},
    {"放弃也是一种智慧", "It's okay to let it go."},
    {"好运正在派送中", "Good luck is on its way."},
    {"事情会比想象顺利", "This may go more smoothly than you think."},
    {"再确认一遍细节", "Check the details once more."},
    {"别让别人替你做主", "Make the call yourself."},
    {"今天宜躺平，不宜硬刚", "Today could use a little less drama."},
    {"勇敢说不，一身轻松", "A simple no will feel good."},
    {"小小放纵一下无妨", "A little treat won't hurt."},
    {"坚持一下就看到曙光", "Give it one more try."},
    {"这个主意有点东西", "There's something to that idea."},
    {"先写个最简单的版本", "Start with the simplest version."},
    {"别被完美主义困住", "Good enough will do."},
    {"去晒晒太阳吧", "Get a little sunshine."},
    {"大概率会有意外收获", "A nice surprise may be waiting."},
    {"先把手头小事清掉", "Clear one small thing first."},
    {"慢就是快，别慌", "Slow down and you'll get there."},
    {"别想太多，开心最重要", "Let yourself enjoy it."},
    {"值得冒一次小险", "Take the small chance."},
    {"暂缓行动，静观其变", "Wait and see."},
    {"答案藏在你的下一杯奶茶里", "Ask again after your next bubble tea."},
    {"把复杂问题拆成两步", "Split it into two steps."},
    {"今天适合果断一点", "Today is a good day to decide."},
    {"不如抛个硬币决定", "Leave it to a coin flip."},
    {"别回头看，往前走", "Keep looking ahead."},
    {"这一局你占上风", "You've got the upper hand."},
    {"先保存进度再说", "Save your progress first."},
    {"听听反面意见也不亏", "Hear the other side out."},
    {"放心，问题不大", "It'll be fine."},
    {"时机还差一点火候", "It needs a bit more time."},
    {"放手去做，结果不会差", "Give it your best shot."},
};

constexpr i18n::Text kMottos[] = {
    {"带薪呼吸，也是核心竞争力", "Taking a deep breath counts as work."},
    {"工作干不完，但鱼必须按时摸", "Your backlog can survive a quick break."},
    {"屏幕亮着，灵魂先放个小假", "Screen on. Brain on break."},
    {"今日目标：优雅地准点下班", "Today's goal is to log off on time."},
    {"代码可以重构，心情不能崩盘", "Refactor the code. Give yourself a break."},
    {"适当摸鱼，有助于延长职业寿命", "A small break goes a long way."},
    {"先喝杯水，剩下的交给缘分", "Drink water. Trust the rest to luck."},
    {"别卷了，旁边工位都在偷笑", "You don't have to win at Monday."},
    {"小歇五分钟，灵感自己找上门", "Take five and see what comes to mind."},
    {"电量够用，心态更要满格", "Charge your battery, too."},
    {"只要我不焦虑，DDL 就追不上我", "The deadline can wait a minute."},
    {"稳住节奏，世界不会因为慢一步塌掉", "The world can wait while you catch up."},
    {"今天也要做一个快乐的桌面生物", "Be nice to your desk buddy today."},
    {"把烦恼敲进木鱼，功德留给自己", "Tap out the stress. Keep the merit."},
    {"人生很多难题，吃顿好的就解了一半", "A good lunch solves half the problem."},
    {"保持微笑，假装一切尽在掌握", "Smile like the build passed."},
};

constexpr size_t kBuiltinFoodCount = sizeof(kBuiltinFoods) / sizeof(kBuiltinFoods[0]);
constexpr size_t kAnswerCount = sizeof(kAnswers) / sizeof(kAnswers[0]);
constexpr size_t kMottoCount = sizeof(kMottos) / sizeof(kMottos[0]);
constexpr int32_t kNumberMinClamp = -99999;
constexpr int32_t kNumberMaxClamp = 99999;

}

RandomEngine::RandomEngine(RawRngFn rng_fn, i18n::Lang language)
    : _rng_fn(std::move(rng_fn))
    , _language(language)
    , _fallback_state(0xA341316Cu)
{
}

uint32_t RandomEngine::nextU32()
{
    if (_rng_fn) {
        return _rng_fn();
    }
    uint32_t x = _fallback_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    _fallback_state = x ? x : 0x9E3779B9u;
    return _fallback_state;
}

uint32_t RandomEngine::uniformBound(uint32_t bound)
{
    if (bound <= 1) {
        return 0;
    }
    const uint32_t first_unbiased_sample = static_cast<uint32_t>(-bound) % bound;
    while (true) {
        const uint32_t sample = nextU32();
        if (sample >= first_unbiased_sample) {
            return sample % bound;
        }
    }
}

int32_t RandomEngine::uniformInt(int32_t min_val, int32_t max_val)
{
    if (min_val > max_val) {
        std::swap(min_val, max_val);
    }
    const uint64_t span = static_cast<uint64_t>(static_cast<int64_t>(max_val) - static_cast<int64_t>(min_val)) + 1ULL;
    if (span >= 0x100000000ULL) {
        return static_cast<int32_t>(nextU32());
    }
    const uint32_t offset = uniformBound(static_cast<uint32_t>(span));
    return static_cast<int32_t>(static_cast<int64_t>(min_val) + static_cast<int64_t>(offset));
}

void RandomEngine::setCustomFoods(std::vector<std::string> custom_names)
{
    _custom_food_strings = std::move(custom_names);
    _custom_food_items.clear();
    _custom_food_items.reserve(_custom_food_strings.size());
    for (const auto &s : _custom_food_strings) {
        if (!s.empty()) {
            _custom_food_items.push_back(FoodItem{s.c_str(), i18n::Text{"自定义", "Custom"}.get(_language), FoodCategory::ALL});
        }
    }
}

size_t RandomEngine::getFoodCount(FoodCategory category) const
{
    if (category == FoodCategory::ALL) {
        return kBuiltinFoodCount + _custom_food_items.size();
    }
    size_t count = 0;
    for (const auto &food : kBuiltinFoods) {
        if (food.zh.category == category) {
            ++count;
        }
    }
    return count;
}

const FoodItem &RandomEngine::pickFood(FoodCategory category, int *last_index_io)
{
    std::vector<const FoodItem *> candidates;
    candidates.reserve(kBuiltinFoodCount + _custom_food_items.size());

    for (const auto &food : kBuiltinFoods) {
        const auto &item = food.get(_language);
        if (category == FoodCategory::ALL || item.category == category) {
            candidates.push_back(&item);
        }
    }
    if (category == FoodCategory::ALL) {
        for (const auto &item : _custom_food_items) {
            candidates.push_back(&item);
        }
    }

    if (candidates.empty()) {
        return kBuiltinFoods[0].get(_language);
    }

    int idx = static_cast<int>(uniformBound(static_cast<uint32_t>(candidates.size())));
    if (last_index_io && candidates.size() > 1 && idx == *last_index_io) {
        idx = (idx + 1 + static_cast<int>(uniformBound(static_cast<uint32_t>(candidates.size() - 1)))) %
              static_cast<int>(candidates.size());
    }
    if (last_index_io) {
        *last_index_io = idx;
    }
    return *candidates[static_cast<size_t>(idx)];
}

size_t RandomEngine::getAnswerCount() const
{
    return kAnswerCount;
}

const char *RandomEngine::pickAnswer(int *last_index_io)
{
    int idx = static_cast<int>(uniformBound(static_cast<uint32_t>(kAnswerCount)));
    if (last_index_io && kAnswerCount > 1 && idx == *last_index_io) {
        idx = (idx + 1 + static_cast<int>(uniformBound(static_cast<uint32_t>(kAnswerCount - 1)))) %
              static_cast<int>(kAnswerCount);
    }
    if (last_index_io) {
        *last_index_io = idx;
    }
    return kAnswers[idx].get(_language);
}

CoinFlipResult RandomEngine::flipCoin()
{
    const bool heads = (uniformBound(2) == 0);
    constexpr i18n::Text labels[] = {{"反面", "Tails"}, {"正面", "Heads"}};
    return CoinFlipResult{heads, labels[heads].get(_language)};
}

DiceRollResult RandomEngine::rollDice(int dice_count)
{
    DiceRollResult res{};
    res.count = std::clamp(dice_count, 1, 3);
    res.total = 0;
    for (int i = 0; i < res.count; ++i) {
        res.values[i] = uniformInt(1, 6);
        res.total += res.values[i];
    }
    return res;
}

RandomRangeResult RandomEngine::pickNumberInRange(int32_t min_val, int32_t max_val)
{
    RandomRangeResult res{};
    res.clamped_min = std::clamp(min_val, kNumberMinClamp, kNumberMaxClamp);
    res.clamped_max = std::clamp(max_val, kNumberMinClamp, kNumberMaxClamp);
    if (res.clamped_min > res.clamped_max) {
        res.valid = false;
        res.value = res.clamped_min;
        return res;
    }
    res.valid = true;
    res.value = uniformInt(res.clamped_min, res.clamped_max);
    return res;
}

size_t RandomEngine::getMottoCount() const
{
    return kMottoCount;
}

const char *RandomEngine::pickMotto(int *last_index_io)
{
    int idx = static_cast<int>(uniformBound(static_cast<uint32_t>(kMottoCount)));
    if (last_index_io && kMottoCount > 1 && idx == *last_index_io) {
        idx = (idx + 1) % static_cast<int>(kMottoCount);
    }
    if (last_index_io) {
        *last_index_io = idx;
    }
    return kMottos[idx].get(_language);
}

}
