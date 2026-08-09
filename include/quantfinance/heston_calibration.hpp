#pragma once

#include <cstddef>
#include <vector>
#include "quantfinance/heston_analytic.hpp"
#include "quantfinance/option_chain.hpp"

namespace qf {
struct HestonCalibrationBounds {
    HestonParameters lower{0.05, 0.0025, 0.02, -0.999, 0.0025};
    HestonParameters upper{10.0, 1.0, 3.0, 0.999, 1.0};
};

struct HestonCalibrationSettings {
    std::size_t max_iterations{40};
    double initial_step_fraction{0.15};
    double step_tolerance{1e-4};
    HestonIntegrationSettings integration{80.0, 800};
};

struct CalibrationResidual {
    double strike{};
    double maturity{};
    OptionType type{OptionType::Call};
    double market_price{};
    double model_price{};
    double error{};
};

struct HestonCalibrationResult {
    HestonParameters parameters;
    double rmse{};
    std::size_t objective_evaluations{};
    std::vector<CalibrationResidual> residuals;
};

[[nodiscard]] HestonCalibrationResult calibrate_heston(
    const std::vector<OptionQuote>& quotes,
    HestonParameters initial,
    HestonCalibrationBounds bounds = {},
    HestonCalibrationSettings settings = {});
}

