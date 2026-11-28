#include "non-elementary-app.hpp"
#include "plane2d.hpp"
#include "plotter.hpp"
#include "quadratures.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>

namespace {

using namespace numeric::quadratures;

struct MethodSpec {
    std::string name;
    QuadratureType type;
    std::size_t initialSubdivisions;
    std::size_t gaussOrder;
};

void printInitialHeader() {
    std::cout << std::left << std::setw(28) << "Method"
              << std::right << std::setw(14) << "I_num"
              << std::setw(14) << "Delta"
              << std::setw(12) << "delta, %"
              << std::setw(10) << "Evals\n";
}

void printInitialRow(const std::string& name, double value, double exact, std::size_t evals) {
    const double absErr = std::abs(exact - value);
    const double relErr = (absErr / std::abs(exact)) * 100.0;
    std::cout << std::left << std::setw(28) << name
              << std::right << std::fixed
              << std::setw(14) << std::setprecision(6) << value
              << std::setw(14) << std::setprecision(6) << absErr
              << std::setw(12) << std::setprecision(4) << relErr
              << std::setw(10) << evals << "\n";
}

void printRungeHeader() {
    std::cout << std::left << std::setw(24) << "Method"
              << std::right << std::setw(14) << "I_final"
              << std::setw(13) << "Delta"
              << std::setw(13) << "Runge err"
              << std::setw(12) << "h_final"
              << std::setw(10) << "n_final"
              << std::setw(7) << "Iter"
              << std::setw(11) << "TotEvals\n";
}

void printRungeRow(const std::string& name, const AdaptiveResult& res, double exact) {
    const double absErr = std::abs(exact - res.value);
    std::cout << std::left << std::setw(24) << name
              << std::right
              << std::fixed << std::setprecision(9) << std::setw(14) << res.value
              << std::scientific << std::setprecision(2)
              << std::setw(13) << absErr
              << std::setw(13) << res.rungeError
              << std::setw(12) << res.step
              << std::fixed << std::setw(10) << res.subdivisions
              << std::setw(7) << res.iterations
              << std::setw(11) << res.totalEvaluations << "\n";
}

plane2d::Points buildConvergenceCurve(const IQuadrature& q,
                                      const Function& f,
                                      Interval interval,
                                      double exact,
                                      std::size_t gaussOrder) {
    plane2d::Points pts;
    for (std::size_t n = 4; n <= 1024; n *= 2) {
        const auto res = q.integrate(f, interval, {n, gaussOrder, false});
        const double err = std::max(std::abs(exact - res.value), 1e-16);
        pts.emplace_back(std::log10(static_cast<double>(n)), std::log10(err));
    }
    return pts;
}

}

void process_non_elementary_quadrature() {
    const Function f = [](double x) {
        return std::exp(-x * x);
    };

    constexpr Interval interval{0.0, 2.0};
    constexpr double h0 = 0.20;
    constexpr std::size_t n0 = 10;
    constexpr double eps = 1e-7;
    const double exact = (std::sqrt(std::acos(-1.0)) / 2.0) * std::erf(2.0);

    std::cout << "Task 2: Numerical Integration of Non-Elementary Function (Variant 1)\n";
    std::cout << "f(x) = exp(-x^2) on [0; 2], h0 = " << h0
              << " (n0 = " << n0 << "), eps = " << std::scientific << eps << "\n";
    std::cout << "Reference value I = (sqrt(pi)/2)*erf(2) = "
              << std::fixed << std::setprecision(10) << exact << "\n\n";

    std::cout << "1. Initial step results (h0 = 0.20, n = 10):\n";
    printInitialHeader();

    const std::array<MethodSpec, 7> initialMethods{{
        {"Left Rectangles", QuadratureType::LeftRectangle, n0, 4},
        {"Right Rectangles", QuadratureType::RightRectangle, n0, 4},
        {"Midpoint Rectangles", QuadratureType::MidpointRectangle, n0, 4},
        {"Trapezoid", QuadratureType::Trapezoid, n0, 4},
        {"Simpson", QuadratureType::Simpson, n0, 4},
        {"Gauss-Legendre (m=2, n=1)", QuadratureType::GaussLegendre, 1, 2},
        {"Gauss-Legendre (m=4, n=10)", QuadratureType::GaussLegendre, n0, 4}
    }};

    for (const auto& m : initialMethods) {
        const auto q = QuadratureFactory::create(m.type);
        const auto res = q->integrate(f, interval, {m.initialSubdivisions, m.gaussOrder, false});
        printInitialRow(m.name, res.value, exact, res.evaluations);
    }

    std::cout << "\n2. Adaptive Runge refinement (target eps = 1e-7):\n";
    printRungeHeader();

    const std::array<MethodSpec, 7> adaptiveMethods{{
        {"Left Rectangles", QuadratureType::LeftRectangle, n0, 4},
        {"Right Rectangles", QuadratureType::RightRectangle, n0, 4},
        {"Midpoint Rectangles", QuadratureType::MidpointRectangle, n0, 4},
        {"Trapezoid", QuadratureType::Trapezoid, n0, 4},
        {"Simpson", QuadratureType::Simpson, n0, 4},
        {"Gauss-Legendre (m=2)", QuadratureType::GaussLegendre, 1, 2},
        {"Gauss-Legendre (m=4)", QuadratureType::GaussLegendre, 1, 4}
    }};

    for (const auto& m : adaptiveMethods) {
        const auto q = QuadratureFactory::create(m.type);
        const AdaptiveOptions opts{m.initialSubdivisions, m.gaussOrder, eps, 24};
        const auto res = integrateWithRunge(*q, f, interval, opts);
        printRungeRow(m.name, res, exact);
    }

    const plot2d::Plotter plotter;

    const auto curvePts = plane2d::tabulate(f, interval.lower, interval.upper, 200);
    const auto gridNodes = plane2d::tabulate_by_step(f, interval.lower, interval.upper, h0);

    plot2d::Plot funcPlot("Task 2: f(x) = exp(-x^2) on [0; 2] (Variant 1)");
    funcPlot.set_labels("x", "f(x)")
        .add_line(curvePts, "f(x) = exp(-x^2)", 3)
        .add_points(gridNodes, "Initial grid nodes (h0 = 0.20)");
    plotter.save(funcPlot, "task2_function.png");

    plot2d::Plot convPlot("Task 2: Error Convergence log10(Delta) vs log10(n)");
    convPlot.set_labels("log10(n)", "log10(|I - I_num|)")
        .add_line_with_points(
            buildConvergenceCurve(LeftRectangleQuadrature{}, f, interval, exact, 4),
            "Left Rectangles (p=1)", 2)
        .add_line_with_points(
            buildConvergenceCurve(MidpointRectangleQuadrature{}, f, interval, exact, 4),
            "Midpoint Rectangles (p=2)", 2)
        .add_line_with_points(
            buildConvergenceCurve(TrapezoidQuadrature{}, f, interval, exact, 4),
            "Trapezoid (p=2)", 2)
        .add_line_with_points(
            buildConvergenceCurve(SimpsonQuadrature{}, f, interval, exact, 4),
            "Simpson (p=4)", 2)
        .add_line_with_points(
            buildConvergenceCurve(GaussLegendreQuadrature{}, f, interval, exact, 2),
            "Gauss-Legendre (m=2, p=4)", 2);
    plotter.save(convPlot, "task2_convergence.png");

    std::cout << "\nPlots saved to task2_function.png and task2_convergence.png" << std::endl;
}