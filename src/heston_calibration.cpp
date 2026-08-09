#include "quantfinance/heston_calibration.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace qf {
namespace {
std::array<double, 5> values(const HestonParameters& p) {
    return {p.mean_reversion, p.long_run_variance, p.volatility_of_variance,
            p.correlation, p.initial_variance};
}
HestonParameters parameters(const std::array<double, 5>& x) {
    return {x[0], x[1], x[2], x[3], x[4]};
}
double objective(
    const std::vector<OptionQuote>& quotes,
    const HestonParameters& p,
    const HestonIntegrationSettings& integration) {
    double weighted_squared_error = 0.0;
    double total_weight = 0.0;
    for (const auto& quote : quotes) {
        const double model = heston_analytic_price(quote.option, p, integration);
        const double error = model - quote.market_price;
        weighted_squared_error += quote.weight * error * error;
        total_weight += quote.weight;
    }
    return std::sqrt(weighted_squared_error / total_weight);
}
}

HestonCalibrationResult calibrate_heston(
    const std::vector<OptionQuote>& quotes,
    HestonParameters initial,
    HestonCalibrationBounds bounds,
    HestonCalibrationSettings settings) {
    if (quotes.empty()) throw std::invalid_argument("Calibration requires at least one quote");
    initial.validate();
    bounds.lower.validate();
    bounds.upper.validate();
    if (settings.max_iterations == 0 || settings.initial_step_fraction <= 0.0 ||
        settings.step_tolerance <= 0.0) {
        throw std::invalid_argument("Invalid calibration settings");
    }
    auto current = values(initial);
    const auto lower = values(bounds.lower);
    const auto upper = values(bounds.upper);
    std::array<double, 5> steps{};
    for (std::size_t i = 0; i < current.size(); ++i) {
        if (lower[i] >= upper[i]) throw std::invalid_argument("Calibration lower bounds must be below upper bounds");
        current[i] = std::clamp(current[i], lower[i], upper[i]);
        steps[i] = settings.initial_step_fraction * (upper[i] - lower[i]);
    }
    std::size_t evaluations = 1;
    double best = objective(quotes, parameters(current), settings.integration);
    for (std::size_t iteration = 0; iteration < settings.max_iterations; ++iteration) {
        bool improved = false;
        for (std::size_t dimension = 0; dimension < current.size(); ++dimension) {
            for (const double direction : {-1.0, 1.0}) {
                auto candidate = current;
                candidate[dimension] = std::clamp(
                    candidate[dimension] + direction * steps[dimension],
                    lower[dimension], upper[dimension]);
                if (candidate[dimension] == current[dimension]) continue;
                const double score = objective(quotes, parameters(candidate), settings.integration);
                ++evaluations;
                if (score < best) {
                    current = candidate;
                    best = score;
                    improved = true;
                }
            }
        }
        if (!improved) {
            for (double& step : steps) step *= 0.5;
        }
        if (*std::max_element(steps.begin(), steps.end()) < settings.step_tolerance) break;
    }
    HestonCalibrationResult result{parameters(current), best, evaluations, {}};
    result.residuals.reserve(quotes.size());
    for (const auto& quote : quotes) {
        const double model = heston_analytic_price(quote.option, result.parameters, settings.integration);
        result.residuals.push_back({quote.option.strike, quote.option.maturity, quote.option.type,
                                    quote.market_price, model, model - quote.market_price});
    }
    return result;
}
}

