#include "midpoint-rectangle-quadrature.hpp"
#include "quadrature-detail.hpp"

namespace numeric::quadratures {

QuadratureResult MidpointRectangleQuadrature::integrate(const Function& f,
                                                        Interval in,
                                                        const QuadratureOptions& opt) const {
    detail::validate(f, in, opt, type());

    QuadratureResult r;
    if (opt.collectNodes) {
        r.nodes.reserve(opt.subdivisions);
    }

    const double h = (in.upper - in.lower) / static_cast<double>(opt.subdivisions);
    for (std::size_t i = 0; i < opt.subdivisions; ++i) {
        detail::evaluate(f, in.lower + (static_cast<double>(i) + 0.5) * h, r, h, opt.collectNodes);
    }
    return r;
}

}