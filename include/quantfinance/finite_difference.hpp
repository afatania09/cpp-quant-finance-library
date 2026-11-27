#pragma once
#include "quantfinance/types.hpp"
#include <cstddef>
namespace qf {
struct PDEGrid {
    std::size_t space_steps{400};
    std::size_t time_steps{400};
    double max_spot{0.0}; // zero selects automatic domain
};
[[nodiscard]] double crank_nicolson_price(const Option& option, PDEGrid grid = {});
}
