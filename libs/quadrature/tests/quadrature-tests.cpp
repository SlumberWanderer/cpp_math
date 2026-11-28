#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "quadratures.hpp"
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>

using namespace numeric::quadratures;
using Catch::Matchers::WithinAbs;

TEST_CASE("Quadrature rules verify Variant 1 Task 1 at h0 = 0.20 (n = 10)", "[quadrature][variant1]") {
    const Function f = [](double x) {
        return x * x * x - 2.0 * x * x + 4.0 * x + 1.0;
    };
    const Interval interval{0.0, 2.0};
    const double exact = 26.0 / 3.0;

    CHECK_THAT(LeftRectangleQuadrature{}.integrate(f, interval, {10, 4}).value, WithinAbs(7.88, 1e-9));
    CHECK_THAT(RightRectangleQuadrature{}.integrate(f, interval, {10, 4}).value, WithinAbs(9.48, 1e-9));
    CHECK_THAT(MidpointRectangleQuadrature{}.integrate(f, interval, {10, 4}).value, WithinAbs(8.66, 1e-9));
    CHECK_THAT(TrapezoidQuadrature{}.integrate(f, interval, {10, 4}).value, WithinAbs(8.68, 1e-9));
    CHECK_THAT(SimpsonQuadrature{}.integrate(f, interval, {10, 4}).value, WithinAbs(exact, 1e-12));
    CHECK_THAT(GaussLegendreQuadrature{}.integrate(f, interval, {1, 2}).value, WithinAbs(exact, 1e-12));
    CHECK_THAT(GaussLegendreQuadrature{}.integrate(f, interval, {1, 4}).value, WithinAbs(exact, 1e-12));
}

TEST_CASE("Quadrature rules verify Variant 1 Task 2 at h0 = 0.20 (n = 10)", "[quadrature][variant1]") {
    const Function f = [](double x) { return std::exp(-x * x); };
    const Interval interval{0.0, 2.0};
    const double exact = (std::sqrt(std::acos(-1.0)) / 2.0) * std::erf(2.0);

    CHECK_THAT(LeftRectangleQuadrature{}.integrate(f, interval, {10, 4}).value, WithinAbs(0.980007, 1e-5));
    CHECK_THAT(RightRectangleQuadrature{}.integrate(f, interval, {10, 4}).value, WithinAbs(0.783670, 1e-5));
    CHECK_THAT(MidpointRectangleQuadrature{}.integrate(f, interval, {10, 4}).value, WithinAbs(0.882202, 1e-5));
    CHECK_THAT(TrapezoidQuadrature{}.integrate(f, interval, {10, 4}).value, WithinAbs(0.881839, 1e-5));
    CHECK_THAT(SimpsonQuadrature{}.integrate(f, interval, {10, 4}).value, WithinAbs(0.882075, 1e-5));
    CHECK_THAT(GaussLegendreQuadrature{}.integrate(f, interval, {10, 4}).value, WithinAbs(exact, 1e-12));
}

TEST_CASE("Adaptive Runge integration reaches target tolerance", "[quadrature][runge]") {
    const Function f = [](double x) { return std::exp(-x * x); };
    const Interval interval{0.0, 2.0};
    const double exact = (std::sqrt(std::acos(-1.0)) / 2.0) * std::erf(2.0);

    const AdaptiveOptions opts{10, 4, 1e-7, 24};

    const auto res_mid = integrateWithRunge(MidpointRectangleQuadrature{}, f, interval, opts);
    REQUIRE(res_mid.converged);
    CHECK_THAT(res_mid.value, WithinAbs(exact, 1e-7));

    const auto res_trap = integrateWithRunge(TrapezoidQuadrature{}, f, interval, opts);
    REQUIRE(res_trap.converged);
    CHECK_THAT(res_trap.value, WithinAbs(exact, 1e-7));

    const auto res_simp = integrateWithRunge(SimpsonQuadrature{}, f, interval, opts);
    REQUIRE(res_simp.converged);
    CHECK_THAT(res_simp.value, WithinAbs(exact, 1e-7));

    const auto res_gl = integrateWithRunge(GaussLegendreQuadrature{}, f, interval, opts);
    REQUIRE(res_gl.converged);
    CHECK_THAT(res_gl.value, WithinAbs(exact, 1e-12));
}

TEST_CASE("Gauss-Legendre canonical nodes are symmetric and normalized", "[quadrature]") {
    for (std::size_t order = 1; order <= 16; ++order) {
        const auto nodes = GaussLegendreQuadrature::canonicalNodes(order);
        REQUIRE(nodes.size() == order);
        double weightSum = 0.0;
        for (std::size_t i = 0; i < order; ++i) {
            CHECK(nodes[i].weight > 0.0);
            CHECK_THAT(nodes[i].x, WithinAbs(-nodes[order - i - 1].x, 1e-12));
            CHECK_THAT(nodes[i].weight, WithinAbs(nodes[order - i - 1].weight, 1e-12));
            weightSum += nodes[i].weight;
        }
        CHECK_THAT(weightSum, WithinAbs(2.0, 1e-12));
    }
}

TEST_CASE("Quadrature validation and factory", "[quadrature]") {
    const std::array<QuadratureType, 6> types{
        QuadratureType::LeftRectangle,
        QuadratureType::RightRectangle,
        QuadratureType::MidpointRectangle,
        QuadratureType::Trapezoid,
        QuadratureType::Simpson,
        QuadratureType::GaussLegendre
    };

    for (const auto type : types) {
        const auto q = QuadratureFactory::create(type);
        REQUIRE(q != nullptr);
        CHECK(q->type() == type);
        CHECK_THAT(q->integrate([](double) { return 2.0; }, {2.0, 0.0}, {4, 4}).value, WithinAbs(-4.0, 1e-12));
    }

    REQUIRE_THROWS_AS(LeftRectangleQuadrature{}.integrate({}, {0.0, 1.0}, {2, 4}), std::invalid_argument);
    REQUIRE_THROWS_AS(SimpsonQuadrature{}.integrate([](double x) { return x; }, {0.0, 1.0}, {3, 4}), std::invalid_argument);
    REQUIRE_THROWS_AS(GaussLegendreQuadrature::canonicalNodes(0), std::invalid_argument);
    REQUIRE_THROWS_AS(GaussLegendreQuadrature::canonicalNodes(65), std::invalid_argument);
    REQUIRE_THROWS_AS(
        MidpointRectangleQuadrature{}.integrate([](double) { return std::numeric_limits<double>::quiet_NaN(); }, {0.0, 1.0}, {2, 4}),
        std::domain_error
    );
}