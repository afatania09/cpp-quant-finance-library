#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string_view>
#include <vector>

#include "quantfinance/heston_analytic.hpp"
#include "quantfinance/heston_calibration.hpp"
#include "quantfinance/option_chain.hpp"

namespace {
int failures = 0;

void expect(bool condition, std::string_view name) {
    if (!condition) {
        std::cerr << "FAIL: " << name << '\n';
        ++failures;
    }
}

void near(double actual, double expected, double tolerance, std::string_view name) {
    if (std::abs(actual - expected) > tolerance) {
        std::cerr << "FAIL: " << name << " expected " << expected << " got " << actual << '\n';
        ++failures;
    }
}

double heston_mc(
    const qf::Option& option,
    const qf::HestonParameters& p,
    std::size_t paths,
    std::size_t steps,
    std::uint64_t seed) {
    std::mt19937_64 engine(seed);
    std::normal_distribution<double> normal;
    const double dt = option.maturity / static_cast<double>(steps);
    const double root_dt = std::sqrt(dt);
    const double independent = std::sqrt(1.0 - p.correlation * p.correlation);
    double sum = 0.0;
    for (std::size_t path = 0; path < paths; ++path) {
        double log_spot = std::log(option.spot);
        double variance = p.initial_variance;
        for (std::size_t step = 0; step < steps; ++step) {
            const double z1 = normal(engine);
            const double z2 = p.correlation * z1 + independent * normal(engine);
            const double positive = std::max(variance, 0.0);
            log_spot += (option.rate - option.dividend_yield - 0.5 * positive) * dt +
                        std::sqrt(positive) * root_dt * z1;
            variance += p.mean_reversion * (p.long_run_variance - positive) * dt +
                        p.volatility_of_variance * std::sqrt(positive) * root_dt * z2;
            variance = std::max(variance, 0.0);
        }
        const double terminal = std::exp(log_spot);
        const double payoff = option.type == qf::OptionType::Call
                                  ? std::max(terminal - option.strike, 0.0)
                                  : std::max(option.strike - terminal, 0.0);
        sum += payoff;
    }
    return std::exp(-option.rate * option.maturity) * sum / static_cast<double>(paths);
}
}

int main() {
    const qf::HestonParameters true_parameters{2.0, 0.04, 0.30, -0.70, 0.04};
    const qf::Option call{100.0, 100.0, 0.05, 0.02, 0.0, 1.0, qf::OptionType::Call};
    auto put = call;
    put.type = qf::OptionType::Put;

    const qf::HestonIntegrationSettings accurate{120.0, 8'000};
    const double call_price = qf::heston_analytic_price(call, true_parameters, accurate);
    const double put_price = qf::heston_analytic_price(put, true_parameters, accurate);
    expect(std::isfinite(call_price) && call_price > 0.0, "finite positive analytic call");
    const double parity = call.spot * std::exp(-call.dividend_yield * call.maturity) -
                          call.strike * std::exp(-call.rate * call.maturity);
    near(call_price - put_price, parity, 1e-9, "Heston put-call parity");

    const double simulation = heston_mc(call, true_parameters, 100'000, 252, 17);
    near(simulation, call_price, 0.20, "Monte Carlo agrees with semi-analytic Heston");

    std::vector<qf::OptionQuote> quotes;
    for (double maturity : {0.5, 1.0}) {
        for (double strike : {90.0, 100.0, 110.0}) {
            auto option = call;
            option.strike = strike;
            option.maturity = maturity;
            quotes.push_back({option, qf::heston_analytic_price(option, true_parameters, {80.0, 1'200}), 1.0});
        }
    }
    const qf::HestonParameters initial{1.5, 0.06, 0.45, -0.40, 0.06};
    qf::HestonCalibrationSettings calibration_settings;
    calibration_settings.max_iterations = 80;
    calibration_settings.initial_step_fraction = 0.05;
    calibration_settings.integration = {80.0, 600};
    const auto calibration = qf::calibrate_heston(quotes, initial, {}, calibration_settings);
    std::cout << "Diagnostic semi-analytic call: " << call_price
              << ", Monte Carlo: " << simulation
              << ", calibration RMSE: " << calibration.rmse << '\n';
    expect(calibration.rmse < 0.12, "synthetic surface calibration RMSE");
    expect(calibration.objective_evaluations > 1, "calibration performs search");
    expect(calibration.residuals.size() == quotes.size(), "one residual per quote");

    const auto csv_path = std::filesystem::temp_directory_path() / "qf_option_chain_test.csv";
    {
        std::ofstream csv(csv_path);
        csv << "strike,maturity,type,market_price,weight\n"
            << "90,0.5,call,12.50,1\n"
            << "100,1.0,put,7.25,2\n";
    }
    const auto parsed = qf::read_option_chain_csv(csv_path, 100.0, 0.05, 0.02);
    expect(parsed.size() == 2, "CSV quote count");
    expect(parsed[0].option.type == qf::OptionType::Call &&
               parsed[1].option.type == qf::OptionType::Put,
           "CSV option types");
    near(parsed[1].weight, 2.0, 0.0, "CSV quote weight");
    std::filesystem::remove(csv_path);

    if (failures == 0) {
        std::cout << "Version 4 Heston validation tests passed.\n"
                  << "Semi-analytic call: " << call_price << '\n'
                  << "Monte Carlo call : " << simulation << '\n'
                  << "Calibration RMSE : " << calibration.rmse << '\n';
    }
    return failures == 0 ? 0 : 1;
}
