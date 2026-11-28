#include "right-rectangle-quadrature.hpp"
#include "quadrature-detail.hpp"

namespace numeric::quadratures {

QuadratureResult RightRectangleQuadrature::integrate(const Function& f,
                                                     Interval in,
                                                     const QuadratureOptions& opt) const {
    detail::validate(f, in, opt, type());

    QuadratureResult r;
    if (opt.collectNodes) {
        r.nodes.reserve(opt.subdivisions);
    }

    const double h = (in.upper - in.lower) / static_cast<double>(opt.subdivisions);
    for (std::size_t i = 0; i < opt.subdivisions; ++i) {
        const double x = (i + 1 == opt.subdivisions)
            ? in.upper
            : in.lower + static_cast<double>(i + 1) * h;
        detail::evaluate(f, x, r, h, opt.collectNodes);
    }
    return r;
}

}