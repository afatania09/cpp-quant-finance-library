#include "quantfinance/finite_difference.hpp"
#include "quantfinance/black_scholes.hpp"
#include <cmath>
#include <iostream>
int main() {
    for(auto type : {qf::OptionType::Call,qf::OptionType::Put}) {
        for(double spot : {80.,100.,120.}) {
            qf::Option o{spot,100.,0.05,0.02,0.2,1.,type};
            const double ref=qf::black_scholes_price(o);
            const double fine=qf::crank_nicolson_price(o,{800,800,500});
            if(!std::isfinite(fine) || std::abs(fine-ref)>0.025) {
                std::cerr << "PDE reference mismatch: " << fine << " vs " << ref << '\n';
                return 1;
            }
        }
    }
    return 0;
}
