#include "quantfinance/option_chain.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace qf {
namespace {
std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}
}

std::vector<OptionQuote> read_option_chain_csv(
    const std::filesystem::path& path,
    double spot,
    double rate,
    double dividend_yield) {
    if (spot <= 0.0) throw std::invalid_argument("Spot must be positive");
    std::ifstream input(path);
    if (!input) throw std::runtime_error("Unable to open option-chain CSV: " + path.string());
    std::string line;
    if (!std::getline(input, line)) throw std::runtime_error("Option-chain CSV is empty");
    if (lower(line).find("strike") == std::string::npos) {
        throw std::runtime_error("Expected CSV header: strike,maturity,type,market_price[,weight]");
    }
    std::vector<OptionQuote> quotes;
    std::size_t line_number = 1;
    while (std::getline(input, line)) {
        ++line_number;
        if (line.empty()) continue;
        std::stringstream row(line);
        std::string strike_text, maturity_text, type_text, price_text, weight_text;
        if (!std::getline(row, strike_text, ',') || !std::getline(row, maturity_text, ',') ||
            !std::getline(row, type_text, ',') || !std::getline(row, price_text, ',')) {
            throw std::runtime_error("Malformed option-chain row " + std::to_string(line_number));
        }
        std::getline(row, weight_text, ',');
        const double strike = std::stod(strike_text);
        const double maturity = std::stod(maturity_text);
        const double market_price = std::stod(price_text);
        const double weight = weight_text.empty() ? 1.0 : std::stod(weight_text);
        const std::string normalized_type = lower(type_text);
        if (strike <= 0.0 || maturity <= 0.0 || market_price <= 0.0 || weight <= 0.0 ||
            (normalized_type != "call" && normalized_type != "put")) {
            throw std::runtime_error("Invalid option-chain values on row " + std::to_string(line_number));
        }
        quotes.push_back({Option{spot, strike, rate, dividend_yield, 0.0, maturity,
                                      normalized_type == "call" ? OptionType::Call : OptionType::Put},
                          market_price, weight});
    }
    if (quotes.empty()) throw std::runtime_error("Option-chain CSV contains no quotes");
    return quotes;
}
}

