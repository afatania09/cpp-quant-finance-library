#include "quantfinance/heston_analytic.hpp"

#include <algorithm>
#include <cmath>
#include <complex>
#include <numbers>
#include <stdexcept>

namespace qf {
namespace {
using Complex = std::complex<double>;
constexpr Complex imaginary{0.0, 1.0};

Complex characteristic(
    Complex u,
    const Option& o,
    const HestonParameters& p) {
    const double kappa = p.mean_reversion;
    const double theta = p.long_run_variance;
    const double sigma = p.volatility_of_variance;
    const double rho = p.correlation;
    const double variance = p.initial_variance;
    const double sigma2 = sigma * sigma;
    const Complex beta = kappa - rho * sigma * imaginary * u;
    const Complex d = std::sqrt(beta * beta + sigma2 * (imaginary * u + u * u));
    const Complex g = (beta - d) / (beta + d);
    const Complex exponential = std::exp(-d * o.maturity);
    const Complex log_term = std::log((1.0 - g * exponential) / (1.0 - g));
    const Complex c = imaginary * u *
                          (std::log(o.spot) +
                           (o.rate - o.dividend_yield) * o.maturity) +
                      (kappa * theta / sigma2) *
                          ((beta - d) * o.maturity - 2.0 * log_term);
    const Complex d_term = ((beta - d) / sigma2) *
                           ((1.0 - exponential) / (1.0 - g * exponential));
    return std::exp(c + d_term * variance);
}

template <typename Function>
double simpson(Function&& function, double upper, std::size_t intervals) {
    if (intervals < 2 || intervals % 2 != 0 || upper <= 0.0) {
        throw std::invalid_argument("Simpson integration requires a positive bound and an even interval count");
    }
    constexpr double epsilon = 1e-8;
    const double step = (upper - epsilon) / static_cast<double>(intervals);
    double sum = function(epsilon) + function(upper);
    for (std::size_t index = 1; index < intervals; ++index) {
        sum += (index % 2 == 0 ? 2.0 : 4.0) *
               function(epsilon + step * static_cast<double>(index));
    }
    return sum * step / 3.0;
}

double probability(
    int probability_index,
    const Option& option,
    const HestonParameters& parameters,
    const HestonIntegrationSettings& settings) {
    const Complex shift = probability_index == 1 ? Complex{0.0, -1.0} : Complex{0.0, 0.0};
    const Complex normalizer = probability_index == 1
                                   ? characteristic(Complex{0.0, -1.0}, option, parameters)
                                   : Complex{1.0, 0.0};
    const double log_strike = std::log(option.strike);
    const auto integrand = [&](double frequency) {
        const Complex u{frequency, 0.0};
        const Complex numerator = std::exp(-imaginary * u * log_strike) *
                                  characteristic(u + shift, option, parameters);
        return std::real(numerator / (imaginary * u * normalizer));
    };
    return 0.5 + simpson(integrand, settings.upper_bound, settings.intervals) /
                     std::numbers::pi;
}
}

double heston_analytic_price(
    const Option& option,
    const HestonParameters& parameters,
    HestonIntegrationSettings settings) {
    option.validate();
    parameters.validate();
    if (option.maturity == 0.0) {
        return option.type == OptionType::Call
                   ? std::max(option.spot - option.strike, 0.0)
                   : std::max(option.strike - option.spot, 0.0);
    }
    if (parameters.volatility_of_variance <= 1e-8) {
        throw std::invalid_argument("Semi-analytic Heston pricing requires positive volatility of variance");
    }
    const double p1 = probability(1, option, parameters, settings);
    const double p2 = probability(2, option, parameters, settings);
    const double call = option.spot * std::exp(-option.dividend_yield * option.maturity) * p1 -
                        option.strike * std::exp(-option.rate * option.maturity) * p2;
    if (option.type == OptionType::Call) return call;
    return call - option.spot * std::exp(-option.dividend_yield * option.maturity) +
           option.strike * std::exp(-option.rate * option.maturity);
}
}

