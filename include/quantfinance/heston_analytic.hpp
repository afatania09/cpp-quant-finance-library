#pragma once

#include <cstddef>
#include "quantfinance/heston.hpp"
#include "quantfinance/types.hpp"

namespace qf {
struct HestonIntegrationSettings {
    double upper_bound{100.0};
    std::size_t intervals{4'000};
};

[[nodiscard]] double heston_analytic_price(
    const Option& option,
    const HestonParameters& parameters,
    HestonIntegrationSettings settings = {});
}

