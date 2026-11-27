#include "quantfinance/finite_difference.hpp"
#include "quantfinance/black_scholes.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace qf {
double crank_nicolson_price(const Option& o, PDEGrid g) {
    o.validate();
    for (double x : {o.spot,o.strike,o.rate,o.dividend_yield,o.volatility,o.maturity,g.max_spot})
        if (!std::isfinite(x)) throw std::invalid_argument("Nonfinite PDE input");
    if (g.space_steps < 4 || g.time_steps < 2 || g.max_spot < 0)
        throw std::invalid_argument("Invalid PDE grid");
    if (o.maturity == 0 || o.volatility == 0) return black_scholes_price(o);
    const auto n = g.space_steps;
    const double top = g.max_spot == 0 ? 5 * std::max(o.spot,o.strike) : g.max_spot;
    if (top <= std::max(o.spot,o.strike)) throw std::invalid_argument("Domain too small");
    const double ds = top / static_cast<double>(n);
    const double dt = o.maturity / static_cast<double>(g.time_steps);
    std::vector<double> v(n+1), rhs(n+1), upper(n+1), diag(n+1);
    for (std::size_t i=0;i<=n;++i) v[i]=payoff(o.type,ds*static_cast<double>(i),o.strike);
    auto step = [&](double tau, double h, double theta) {
        const double k = o.strike*std::exp(-o.rate*tau);
        const double s = top*std::exp(-o.dividend_yield*tau);
        const double left = o.type==OptionType::Put ? k : 0;
        const double right = o.type==OptionType::Call ? std::max(0.0,s-k) : 0;
        for (std::size_t i=1;i<n;++i) {
            const double j=static_cast<double>(i);
            const double a=0.5*(o.volatility*o.volatility*j*j-(o.rate-o.dividend_yield)*j);
            const double b=-o.volatility*o.volatility*j*j-o.rate;
            const double c=0.5*(o.volatility*o.volatility*j*j+(o.rate-o.dividend_yield)*j);
            const double l=-theta*h*a;
            diag[i]=1-theta*h*b;
            upper[i]=-theta*h*c;
            rhs[i]=v[i]+(1-theta)*h*(a*v[i-1]+b*v[i]+c*v[i+1]);
            if(i==1) rhs[i]-=l*left;
            else { const double m=l/diag[i-1]; diag[i]-=m*upper[i-1]; rhs[i]-=m*rhs[i-1]; }
            if(i==n-1) rhs[i]-=upper[i]*right;
            if(!std::isfinite(diag[i]) || std::abs(diag[i])<1e-14) throw std::runtime_error("PDE singular pivot");
        }
        v[0]=left; v[n]=right;
        for(std::size_t i=n-1;i>0;--i)
            v[i]=(rhs[i]-(i==n-1?0:upper[i]*v[i+1]))/diag[i];
    };
    // Rannacher startup: two implicit half steps smooth the payoff kink.
    step(dt/2,dt/2,1); step(dt,dt/2,1);
    for(std::size_t t=2;t<=g.time_steps;++t) step(static_cast<double>(t)*dt,dt,0.5);
    const double x=o.spot/ds;
    const auto i=std::min(n-1,static_cast<std::size_t>(x));
    return v[i]+(x-static_cast<double>(i))*(v[i+1]-v[i]);
}
}
