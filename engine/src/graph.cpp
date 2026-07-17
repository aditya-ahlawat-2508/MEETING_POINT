#include "mpf/graph.hpp"

#include <cmath>

namespace mpf {

double haversineMeters(float lat1, float lon1, float lat2, float lon2) {
    constexpr double kEarthRadiusM = 6371000.0;
    constexpr double kDegToRad = M_PI / 180.0;

    const double phi1 = static_cast<double>(lat1) * kDegToRad;
    const double phi2 = static_cast<double>(lat2) * kDegToRad;
    const double dPhi = (static_cast<double>(lat2) - static_cast<double>(lat1)) * kDegToRad;
    const double dLambda = (static_cast<double>(lon2) - static_cast<double>(lon1)) * kDegToRad;

    const double a = std::sin(dPhi / 2) * std::sin(dPhi / 2) +
                      std::cos(phi1) * std::cos(phi2) * std::sin(dLambda / 2) * std::sin(dLambda / 2);
    const double c = 2 * std::atan2(std::sqrt(a), std::sqrt(1 - a));
    return kEarthRadiusM * c;
}

}  // namespace mpf
