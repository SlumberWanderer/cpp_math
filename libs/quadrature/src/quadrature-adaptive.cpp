#include "quadrature-adaptive.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace numeric::quadratures {

std::size_t methodAccuracyOrder(QuadratureType type, std::size_t gaussOrder) noexcept {
    switch (type) {
        case QuadratureType::LeftRectangle:
        case QuadratureType::RightRectangle:
            return 1;
        case QuadratureType::MidpointRectangle:
        case QuadratureType::Trapezoid:
            return 2;
        case QuadratureType::Simpson:
            return 4;
        case QuadratureType::GaussLegendre:
            return std::max<std::size_t>(2, 2 * gaussOrder);
    }
    return 1;
}

AdaptiveResult integrateWithRunge(const IQuadrature& quadrature,
                                  const Function& f,
                                  Interval interval,
                                  const AdaptiveOptions& options) {
    if (!std::isfinite(options.tolerance) || options.tolerance <= 0.0) {
        throw std::invalid_argument("Tolerance must be finite and positive");
    }
    if (options.initialSubdivisions == 0) {
        throw std::invalid_argument("Initial subdivisions must be positive");
    }

    const std::size_t order = methodAccuracyOrder(quadrature.type(), options.gaussOrder);
    const int clampedOrder = static_cast<int>(std::min<std::size_t>(order, 30));
    const double rungeDivisor = std::ldexp(1.0, clampedOrder) - 1.0;

    std::size_t n = options.initialSubdivisions;
    QuadratureResult prev = quadrature.integrate(f, interval, {n, options.gaussOrder, false});

    AdaptiveResult res;
    res.value = prev.value;
    res.subdivisions = n;
    res.step = std::abs(interval.upper - interval.lower) / static_cast<double>(n);
    res.totalEvaluations = prev.evaluations;

    for (std::size_t iter = 1; iter <= options.maxIterations; ++iter) {
        if (n > std::numeric_limits<std::size_t>::max() / 2) {
            break;
        }
        n *= 2;
        QuadratureResult curr = quadrature.integrate(f, interval, {n, options.gaussOrder, false});
        res.totalEvaluations += curr.evaluations;

        const double err = std::abs(curr.value - prev.value) / rungeDivisor;
        res.value = curr.value;
        res.rungeError = err;
        res.subdivisions = n;
        res.step = std::abs(interval.upper - interval.lower) / static_cast<double>(n);
        res.iterations = iter;

        if (err <= options.tolerance) {
            res.converged = true;
            return res;
        }
        prev = std::move(curr);
    }

    return res;
}

}