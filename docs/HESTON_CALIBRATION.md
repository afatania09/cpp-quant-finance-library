# Heston pricing and calibration workflow

Version 4 introduces an independent semi-analytic Heston reference engine and a
bounded calibration workflow. This addresses a key weakness in a simulation-only
implementation: a reproducible Monte Carlo result is not necessarily a correct
one.

## Pricing reference

The reference implementation evaluates the risk-neutral Heston characteristic
function and recovers the two exercise probabilities by numerical Fourier
integration. Composite Simpson integration is used with an explicit upper bound
and even interval count. European put prices are obtained through put-call
parity.

The automated validation compares the reference price with a separately coded
full-truncation Euler Monte Carlo simulation. For the documented parameter set,
the analytic call is approximately `9.0595` and the 100,000-path simulation is
approximately `9.0455`. Their small difference includes sampling and time-step
discretisation error.

## CSV format

The calibration program accepts:

```csv
strike,maturity,type,market_price,weight
90,0.5,call,12.97320,1
100,0.5,call,6.20235,1
```

`type` must be `call` or `put`. `weight` is optional and defaults to one. Spot,
risk-free rate and dividend yield are command-line inputs shared by the chain.
Real data should normally use a defensible mid-price and exclude stale, crossed
or economically meaningless quotes before calibration.

## Run calibration

```bash
./build/heston_calibrate data/sample_option_chain.csv 100 0.05 0.02
```

The program prints the calibrated parameters and weighted price RMSE, then
writes one model-versus-market residual per quote to `heston_residuals.csv`.

## Optimisation

Calibration uses deterministic bounded coordinate pattern search. The method is
transparent, reproducible and dependency-free, but it is not claimed to be the
best global optimiser. Heston objectives can have multiple local minima and
poorly identified parameter combinations. Results should therefore be checked
using several starting points, parameter stability, holdout expiries and
residual patterns—not RMSE alone.

## Sample data warning

`data/sample_option_chain.csv` is explicitly synthetic and generated from the
same model for a reproducible demonstration. It is not presented as a live
exchange option chain. The CSV interface is designed so that a properly licensed
and cleaned market dataset can be supplied later without changing the engine.
