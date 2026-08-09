#pragma once

#include <filesystem>
#include <vector>
#include "quantfinance/types.hpp"

namespace qf {
struct OptionQuote {
    Option option;
    double market_price{};
    double weight{1.0};
};

[[nodiscard]] std::vector<OptionQuote> read_option_chain_csv(
    const std::filesystem::path& path,
    double spot,
    double rate,
    double dividend_yield);
}

