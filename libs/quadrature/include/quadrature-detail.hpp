#pragma once
#include "quadrature-types.hpp"

namespace numeric::quadratures::detail {

void validate(const Function& f,
              Interval interval,
              const QuadratureOptions& options,
              QuadratureType type);

void evaluate(const Function& f,
              double x,
              QuadratureResult& result,
              double weight,
              bool collectNodes = true);

} 