#pragma once
#include "quadrature.hpp"
#include <memory>

namespace numeric::quadratures {

class QuadratureFactory final {
public:
    [[nodiscard]] static std::unique_ptr<IQuadrature> create(QuadratureType type);
};

} 