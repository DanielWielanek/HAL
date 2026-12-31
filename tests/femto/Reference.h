#pragma once
#include <TLorentzVector.h>
#include <TVector3.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace ref {
  enum class Bg { Perfect, Mixed, Rotated, Hemisphere, Charged };
  enum class Frame { LCMS, PRF };
  struct Q {
    double out, side, lon, scalar;
  };
  inline TLorentzVector Transform(TLorentzVector b, Bg bg) {
    if (bg == Bg::Rotated || bg == Bg::Hemisphere) b.SetPxPyPzE(-b.Px(), -b.Py(), bg == Bg::Hemisphere ? -b.Pz() : b.Pz(), b.E());
    return b;
  }
  // Independent construction using ROOT Lorentz transforms, not HAL component formulas.
  inline Q Momentum(TLorentzVector a, TLorentzVector b, Frame frame, Bg bg = Bg::Perfect) {
    b              = Transform(b, bg);
    const auto sum = a + b;
    if (sum.Pt() < 1e-12) throw std::runtime_error("undefined out axis in reference");
    const auto q       = a - b;
    const double qinv  = std::sqrt(std::abs(q.M2()));
    const double betaZ = -sum.Pz() / sum.E();
    a.Boost(0, 0, betaZ);
    b.Boost(0, 0, betaZ);
    const double phi = -(a + b).Phi();
    a.RotateZ(phi);
    b.RotateZ(phi);
    if (frame == Frame::LCMS) {
      auto d = a - b;
      return {d.Px(), d.Py(), d.Pz(), qinv};
    }
    const auto s = a + b;
    a.Boost(-s.BoostVector());
    return {a.Px(), a.Py(), a.Pz(), std::copysign(a.P(), a.Px() > 0 ? 1. : -1.)};
  }
  inline TLorentzVector P(double x, double y, double z, double m) {
    TLorentzVector p;
    p.SetXYZM(x, y, z, m);
    return p;
  }
  inline double BoseWeight(const TLorentzVector& a, const TLorentzVector& b, const TLorentzVector& x1, const TLorentzVector& x2) {
    return 1. + std::cos((a - b).Dot(x1 - x2) / 0.197327);
  }
}  // namespace ref
