cmake_minimum_required(VERSION 3.20)
project(cpp_quant_finance_library VERSION 4.0.0 LANGUAGES CXX)

option(QF_BUILD_TESTS "Build the test suite" ON)
option(QF_BUILD_EXAMPLES "Build example applications" ON)
option(QF_BUILD_BENCHMARKS "Build performance and convergence benchmarks" ON)

find_package(Threads REQUIRED)

add_library(quantfinance
    src/finite_difference.cpp
    src/black_scholes.cpp
    src/binomial_tree.cpp
    src/trinomial_tree.cpp
    src/monte_carlo.cpp
    src/heston.cpp
    src/heston_analytic.cpp
    src/heston_calibration.cpp
    src/option_chain.cpp
    src/implied_volatility.cpp
    src/fixed_income.cpp
    src/risk.cpp
)
add_library(QuantFinance::quantfinance ALIAS quantfinance)
target_link_libraries(quantfinance PUBLIC Threads::Threads)

target_include_directories(quantfinance
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_compile_features(quantfinance PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(quantfinance PRIVATE /W4 /permissive-)
else()
    target_compile_options(quantfinance PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()

if(QF_BUILD_EXAMPLES)
    add_executable(pricing_demo examples/pricing_demo.cpp)
    target_link_libraries(pricing_demo PRIVATE QuantFinance::quantfinance)

    add_executable(quant_cli apps/quant_cli.cpp)
    target_link_libraries(quant_cli PRIVATE QuantFinance::quantfinance)

    add_executable(heston_calibrate apps/heston_calibrate.cpp)
    target_link_libraries(heston_calibrate PRIVATE QuantFinance::quantfinance)
endif()

if(QF_BUILD_BENCHMARKS)
    add_executable(pricing_benchmark benchmarks/pricing_benchmark.cpp)
    target_link_libraries(pricing_benchmark PRIVATE QuantFinance::quantfinance)
endif()

include(CTest)
if(BUILD_TESTING AND QF_BUILD_TESTS)
    add_executable(finite_difference_tests tests/test_finite_difference.cpp)
    target_link_libraries(finite_difference_tests PRIVATE QuantFinance::quantfinance)
    add_test(NAME finite_difference_tests COMMAND finite_difference_tests)

    add_executable(quantfinance_tests tests/test_quant_finance.cpp)
    target_link_libraries(quantfinance_tests PRIVATE QuantFinance::quantfinance)
    add_test(NAME quantfinance_tests COMMAND quantfinance_tests)

    add_executable(heston_calibration_tests tests/test_heston_calibration.cpp)
    target_link_libraries(heston_calibration_tests PRIVATE QuantFinance::quantfinance)
    add_test(NAME heston_calibration_tests COMMAND heston_calibration_tests)
endif()
