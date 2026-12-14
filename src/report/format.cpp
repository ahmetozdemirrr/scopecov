#include "report/format.hpp"

#include <algorithm>
#include <format>

namespace scopecov {

std::string percent(const Ratio &ratio) {
    if (ratio.total == 0) {
        return "-";
    }
    return std::format("{:.1f}%", static_cast<double>(ratio.covered) * 100.0 /
                                      static_cast<double>(ratio.total));
}

std::string missing_outcomes(const Condition &decision) {
    std::vector<unsigned> conditions = decision.not_true;
    conditions.insert(conditions.end(), decision.not_false.begin(), decision.not_false.end());
    std::ranges::sort(conditions);
    const auto [last, end] = std::ranges::unique(conditions);
    conditions.erase(last, end);
    std::string text;
    for (const unsigned c : conditions) {
        const bool t = std::ranges::binary_search(decision.not_true, c);
        const bool f = std::ranges::binary_search(decision.not_false, c);
        text += std::format("{}#{} {}", text.empty() ? "" : ", ", c,
                            t && f ? "true/false"
                            : t    ? "true"
                                   : "false");
    }
    return text;
}

} // namespace scopecov
