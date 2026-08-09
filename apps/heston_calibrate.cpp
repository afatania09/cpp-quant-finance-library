#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

#include "quantfinance/heston_calibration.hpp"
#include "quantfinance/option_chain.hpp"

int main(int argc, char** argv) {
    if (argc < 5 || argc > 6) {
        std::cerr << "Usage: heston_calibrate <chain.csv> <spot> <rate> <dividend_yield> [residuals.csv]\n";
        return 1;
    }
    try {
        const std::filesystem::path chain_path = argv[1];
        const double spot = std::stod(argv[2]);
        const double rate = std::stod(argv[3]);
        const double dividend = std::stod(argv[4]);
        const std::filesystem::path residual_path =
            argc == 6 ? std::filesystem::path(argv[5]) : std::filesystem::path("heston_residuals.csv");

        const auto quotes = qf::read_option_chain_csv(chain_path, spot, rate, dividend);
        const qf::HestonParameters initial{
            .mean_reversion = 1.50,
            .long_run_variance = 0.06,
            .volatility_of_variance = 0.45,
            .correlation = -0.40,
            .initial_variance = 0.06,
        };
        qf::HestonCalibrationSettings settings;
        settings.max_iterations = 80;
        settings.initial_step_fraction = 0.05;
        settings.integration = {80.0, 800};
        const auto result = qf::calibrate_heston(quotes, initial, {}, settings);

        std::cout << std::fixed << std::setprecision(8)
                  << "Heston calibration completed\n"
                  << "Quotes               : " << quotes.size() << '\n'
                  << "Objective evaluations: " << result.objective_evaluations << '\n'
                  << "Price RMSE           : " << result.rmse << '\n'
                  << "kappa                : " << result.parameters.mean_reversion << '\n'
                  << "theta                : " << result.parameters.long_run_variance << '\n'
                  << "sigma                : " << result.parameters.volatility_of_variance << '\n'
                  << "rho                  : " << result.parameters.correlation << '\n'
                  << "v0                   : " << result.parameters.initial_variance << '\n';

        std::ofstream output(residual_path);
        if (!output) throw std::runtime_error("Unable to create residual output file");
        output << "strike,maturity,type,market_price,model_price,error\n";
        output << std::fixed << std::setprecision(10);
        for (const auto& residual : result.residuals) {
            output << residual.strike << ',' << residual.maturity << ','
                   << (residual.type == qf::OptionType::Call ? "call" : "put") << ','
                   << residual.market_price << ',' << residual.model_price << ','
                   << residual.error << '\n';
        }
        std::cout << "Residual report       : " << residual_path.string() << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Calibration error: " << error.what() << '\n';
        return 1;
    }
}

