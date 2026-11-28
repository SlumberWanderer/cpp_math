#pragma once
#include "quadrature.hpp"
#include <cstddef>

namespace numeric::quadratures {

struct AdaptiveOptions {
    std::size_t initialSubdivisions = 10;
    std::size_t gaussOrder = 4;
    double tolerance = 1e-6;
    std::size_t maxIterations = 24;
};

struct AdaptiveResult {
    double value = 0.0;
    double rungeError = 0.0;
    double step = 0.0;
    std::size_t subdivisions = 0;
    std::size_t iterations = 0;
    std::size_t totalEvaluations = 0;
    bool converged = false;
};

[[nodiscard]] std::size_t methodAccuracyOrder(QuadratureType type, std::size_t gaussOrder = 4) noexcept;

[[nodiscard]] AdaptiveResult integrateWithRunge(const IQuadrature& quadrature,
                                                const Function& f,
                                                Interval interval,
                                                const AdaptiveOptions& options = {});

}