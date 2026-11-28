#pragma once
#include "quadrature.hpp"

namespace numeric::quadratures {

class MidpointRectangleQuadrature final : public IQuadrature {
public:
    [[nodiscard]] QuadratureResult integrate(const Function& f,
                                             Interval interval,
                                             const QuadratureOptions& options) const override;

    [[nodiscard]] QuadratureType type() const noexcept override {
        return QuadratureType::MidpointRectangle;
    }
};

}