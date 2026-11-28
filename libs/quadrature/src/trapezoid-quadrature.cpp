#include "trapezoid-quadrature.hpp"
#include "quadrature-detail.hpp"

namespace numeric::quadratures {

QuadratureResult TrapezoidQuadrature::integrate(const Function& f,
                                                Interval in,
                                                const QuadratureOptions& opt) const {
    detail::validate(f, in, opt, type());

    QuadratureResult r;
    if (opt.collectNodes) {
        r.nodes.reserve(opt.subdivisions + 1);
    }

    const double h = (in.upper - in.lower) / static_cast<double>(opt.subdivisions);
    for (std::size_t i = 0; i < opt.subdivisions; ++i) {
        const double weight = (i == 0) ? (h / 2.0) : h;
        detail::evaluate(f, in.lower + static_cast<double>(i) * h, r, weight, opt.collectNodes);
    }
    detail::evaluate(f, in.upper, r, h / 2.0, opt.collectNodes);
    return r;
}

}