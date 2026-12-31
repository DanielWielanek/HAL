#include "Decay.h"
#include "TestDataUtils.h"
#include <TDatabasePDG.h>
#include <TParticlePDG.h>
#include <TRandom.h>
#include <array>
#include <cmath>
#include <limits>

namespace {
  double Mass(int pdg) {
    auto* p = TDatabasePDG::Instance()->GetParticle(pdg);
    CHECK(p);
    return p->Mass();
  }
  struct Products {
    Hal::McTrack a, b, c;
    std::vector<Hal::McTrack*> v {&a, &b, &c};
  };
  void Mother(Hal::McTrack& m, int pdg, bool moving = false) {
    m.SetPdg(pdg);
    m.SetThisID(7);
    m.SetMomentum(moving ? .4 : 0., moving ? -.2 : 0., moving ? .6 : 0., 0.);
    m.SetMass(Mass(pdg));
    m.SetFreezeoutPosition(1, 2, 3, 4);
  }
  void CheckDecay(const Hal::McTrack& mother, const Products& p, int n, const std::vector<int>& pdgs) {
    TLorentzVector sum;
    for (int i = 0; i < n; ++i) {
      auto* t = p.v[i];
      CHECK(t->GetPdg() == pdgs[i] && t->GetMotherIndex() == mother.GetThisID());
      NEAR(t->GetMomentum().M2(), Mass(pdgs[i]) * Mass(pdgs[i]), 1e-10 * (1. + t->GetE() * t->GetE()));
      sum += t->GetMomentum();
      FourNear(t->GetFreezeoutPosition(), p.a.GetFreezeoutPosition(), 1e-8);
    }
    FourNear(sum, mother.GetMomentum(), 1e-9 * (1. + mother.GetE()));
    const auto dx = p.a.GetFreezeoutPosition() - mother.GetFreezeoutPosition();
    CHECK(std::isfinite(dx.T()) && dx.T() >= 0);
    auto beta = mother.GetMomentum().BoostVector();
    NEAR(dx.X(), beta.X() * dx.T(), 1e-8);
    NEAR(dx.Y(), beta.Y() * dx.T(), 1e-8);
    NEAR(dx.Z(), beta.Z() * dx.T(), 1e-8);
  }
  void Thresholds() {
    Hal::DecayChannel two(2212, -211, 1.), three(211, -211, 111, 1.);
    CHECK(two.Init() && three.Init());
    NEAR(two.GetMassThreshold(), Mass(2212) + Mass(-211), 1e-12);
    NEAR(three.GetMassThreshold(), Mass(211) + Mass(-211) + Mass(111), 1e-12);
  }
  void InvalidPDG() {
    Hal::Decay d(3122);
    d.AddDecayChannel(Hal::DecayChannel(99999999, -211, 1.));
    CHECK(!d.Init());
  }
  void InvalidBR() {
    for (double br : {-1., std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 0.}) {
      Hal::Decay d(3122);
      d.AddDecayChannel(Hal::DecayChannel(2212, -211, br));
      CHECK(!d.Init());
    }
  }
  void Empty() {
    Hal::Decay d(3122);
    CHECK(!d.Init());
  }
  void Reinit() {
    // A second call may return false or be idempotent; physics must not change.
    Hal::Decay d(3122);
    d.AddDecayChannel(Hal::DecayChannel(2212, -211, 1.));
    CHECK(d.Init());
    d.Init();
    Hal::McTrack m;
    Mother(m, 3122);
    Products p;
    CHECK(d.DecayParticle(m, p.v) == 2);
    CheckDecay(m, p, 2, {2212, -211});
  }
  void Kinematics(int n, bool bw) {
    const int pdg                    = n == 2 ? 3122 : 223;
    const std::vector<int> daughters = n == 2 ? std::vector<int> {2212, -211} : std::vector<int> {211, -211, 111};
    Hal::Decay d(pdg);
    if (n == 2)
      d.AddDecayChannel(Hal::DecayChannel(2212, -211, 1.));
    else
      d.AddDecayChannel(Hal::DecayChannel(211, -211, 111, 1.));
    d.SetGamma(.02);
    d.EnableBreightWigner(bw);
    CHECK(d.Init());
    for (int i = 0; i < 1000; ++i) {
      Hal::McTrack m;
      Mother(m, pdg, i % 2);
      const auto original = m.GetMomentum();
      Products p;
      CHECK(d.DecayParticle(m, p.v) == n);
      CheckDecay(m, p, n, daughters);
      NEAR(m.GetPx(), original.Px(), 1e-12);
      NEAR(m.GetPy(), original.Py(), 1e-12);
      NEAR(m.GetPz(), original.Pz(), 1e-12);
      if (!bw) FourNear(m.GetMomentum(), original);
    }
  }
  void Two() { Kinematics(2, false); }
  void Three() { Kinematics(3, false); }
  void BW() {
    Kinematics(2, true);
    Kinematics(3, true);
  }
  void AtThreshold() {
    Hal::Decay d(223);
    d.AddDecayChannel(Hal::DecayChannel(321, -321, 111, 1.));
    CHECK(!d.Init());
  }
  void Branching() {
    Hal::Decay d(3122);
    d.AddDecayChannel(Hal::DecayChannel(2212, -211, 2.));
    d.AddDecayChannel(Hal::DecayChannel(2112, 111, 3.));
    d.SetGamma(.01);
    CHECK(d.Init());
    constexpr int N = 30000;
    int count       = 0;
    Products p;
    for (int i = 0; i < N; ++i) {
      Hal::McTrack m;
      Mother(m, 3122);
      CHECK(d.DecayParticle(m, p.v) == 2);
      CHECK(p.a.GetPdg() == 2212 || p.a.GetPdg() == 2112);
      count += p.a.GetPdg() == 2212;
    }
    NEAR(double(count) / N, .4, .02);
  }
  void Isotropy(int n) {
    Hal::Decay d(n == 2 ? 3122 : 223);
    if (n == 2)
      d.AddDecayChannel(Hal::DecayChannel(2212, -211, 1.));
    else
      d.AddDecayChannel(Hal::DecayChannel(211, -211, 111, 1.));
    d.SetGamma(.02);
    CHECK(d.Init());
    constexpr int N = 25000;
    double x = 0, y = 0, z = 0, xx = 0, yy = 0, zz = 0, xy = 0, xz = 0, yz = 0;
    Products p;
    for (int i = 0; i < N; ++i) {
      Hal::McTrack m;
      Mother(m, n == 2 ? 3122 : 223);
      CHECK(d.DecayParticle(m, p.v) == n);
      auto v = p.a.GetMomentum().Vect();
      CHECK(v.Mag() > 0);
      v = v.Unit();
      x += v.X();
      y += v.Y();
      z += v.Z();
      xx += v.X() * v.X();
      yy += v.Y() * v.Y();
      zz += v.Z() * v.Z();
      xy += v.X() * v.Y();
      xz += v.X() * v.Z();
      yz += v.Y() * v.Z();
    }
    for (double s : {x, y, z, xy, xz, yz})
      NEAR(s / N, 0., .025);
    for (double s : {xx, yy, zz})
      NEAR(s / N, 1. / 3., .025);
  }
  void Iso2() { Isotropy(2); }
  void Iso3() { Isotropy(3); }
  void Lifetime() {
    constexpr double width = .025, hbarc = .19732698, hbar = 6.582119569e-25;
    Hal::Decay a(3122), b(3122), c(3122);
    a.SetGamma(width);
    b.SetMeanTime(hbar / width);
    c.SetHalfLife(std::log(2.) * hbar / width);
    for (auto* d : {&a, &b, &c}) {
      d->AddDecayChannel(Hal::DecayChannel(2212, -211, 1.));
      CHECK(d->Init());
      constexpr int N = 20000;
      for (bool moving : {false, true}) {
        double sum = 0, sq = 0;
        int below = 0;
        Products p;
        for (int i = 0; i < N; ++i) {
          Hal::McTrack m;
          Mother(m, 3122, moving);
          CHECK(d->DecayParticle(m, p.v) == 2);
          double t = (p.a.GetFreezeoutPosition().T() - 4.) * m.GetMass() / m.GetE();
          CHECK(std::isfinite(t) && t >= 0);
          sum += t;
          sq += t * t;
          below += t < hbarc / width;
        }
        double mean = sum / N, target = hbarc / width;
        NEAR(mean / target, 1., .04);
        NEAR((sq / N - mean * mean) / (target * target), 1., .10);
        NEAR(double(below) / N, 1. - std::exp(-1.), .025);
      }
    }
  }
  void Dalitz() {
    // For a constant matrix element, dPhi_3 is uniform in E1,E2 in the
    // mother's rest frame. Independently integrate the kinematic region.
    const double M = Mass(223), m1 = Mass(211), m2 = Mass(-211), m3 = Mass(111);
    const double Q     = M - m1 - m2 - m3;
    constexpr int bins = 8, grid = 640, N = 50000;
    std::array<int, bins * bins> expected {}, observed {};
    int area = 0;
    for (int i = 0; i < grid; ++i)
      for (int j = 0; j < grid; ++j) {
        double e1 = m1 + Q * (i + .5) / grid, e2 = m2 + Q * (j + .5) / grid;
        double e3 = M - e1 - e2;
        if (e3 < m3) continue;
        double p1 = std::sqrt(e1 * e1 - m1 * m1), p2 = std::sqrt(e2 * e2 - m2 * m2);
        double p3sq = e3 * e3 - m3 * m3;
        if (p3sq < (p1 - p2) * (p1 - p2) || p3sq > (p1 + p2) * (p1 + p2)) continue;
        ++expected[(i * bins / grid) * bins + j * bins / grid];
        ++area;
      }
    CHECK(area > 0);
    Hal::Decay d(223);
    d.AddDecayChannel(Hal::DecayChannel(211, -211, 111, 1.));
    d.SetGamma(.02);
    CHECK(d.Init());
    Products p;
    for (int k = 0; k < N; ++k) {
      Hal::McTrack m;
      Mother(m, 223);
      CHECK(d.DecayParticle(m, p.v) == 3);
      int i = int(bins * (p.a.GetE() - m1) / Q);
      int j = int(bins * (p.b.GetE() - m2) / Q);
      CHECK(i >= 0 && i < bins && j >= 0 && j < bins);
      ++observed[i * bins + j];
    }
    // Loose per-cell tolerances include statistical and grid-integration error.
    for (int i = 0; i < bins * bins; ++i) {
      double e = double(expected[i]) * N / area;
      NEAR(observed[i], e, 7. * std::sqrt(e + 1.) + 12.);
    }
  }
  void BWSpectrum() {
    constexpr double width = .04;
    const double center = Mass(3122), threshold = Mass(2212) + Mass(-211);
    auto cdf   = [&](double m) { return .5 + std::atan(2 * (m - center) / width) / std::acos(-1.); };
    double cut = cdf(threshold);
    Hal::Decay d(3122);
    d.AddDecayChannel(Hal::DecayChannel(2212, -211, 1.));
    d.SetGamma(width);
    d.EnableBreightWigner();
    CHECK(d.Init());
    constexpr int N = 25000;
    int low = 0, mid = 0, high = 0;
    Products p;
    for (int i = 0; i < N; ++i) {
      Hal::McTrack m;
      Mother(m, 3122);
      CHECK(d.DecayParticle(m, p.v) == 2);
      double mass = m.GetMass();
      CHECK(std::isfinite(mass) && mass > threshold);
      low += mass < center - width / 2;
      mid += mass < center;
      high += mass < center + width / 2;
    }
    if (center - width / 2 > threshold) NEAR(double(low) / N, (cdf(center - width / 2) - cut) / (1 - cut), .025);
    NEAR(double(mid) / N, (cdf(center) - cut) / (1 - cut), .025);
    NEAR(double(high) / N, (cdf(center + width / 2) - cut) / (1 - cut), .025);
  }
  void AddToEvent() {
    TestMcEvent ev;
    auto* m = AddMc(ev, 1, 3122);
    Mother(*m, 3122, true);
    m->SetThisID(0);
    Hal::Decay d(3122);
    d.AddDecayChannel(Hal::DecayChannel(2212, -211, 1.));
    d.SetGamma(.02);
    CHECK(d.Init());
    Products p;
    CHECK(d.DecayParticle(*m, p.v, true) == 2);
    CHECK(ev.GetTotalTrackNo() == 3);
    for (int i = 1; i <= 2; ++i) {
      auto* t = static_cast<Hal::McTrack*>(ev.GetTrack(i));
      CHECK(t->GetThisID() == i && t->GetEvent() == &ev && t->GetMotherIndex() == 0);
      CHECK(t->GetPdg() == p.v[i - 1]->GetPdg());
      FourNear(t->GetMomentum(), p.v[i - 1]->GetMomentum());
    }
  }
}  // namespace
int main(int argc, char** argv) {
  gRandom->SetSeed(43217);
  return RunCase(argc,
                 argv,
                 {{"DecayThresholds", Thresholds},
                  {"DecayInvalidPDG", InvalidPDG},
                  {"DecayInvalidBR", InvalidBR},
                  {"DecayEmpty", Empty},
                  {"DecayReinit", Reinit},
                  {"Decay2Body", Two},
                  {"Decay3Body", Three},
                  {"DecayBreitWigner", BW},
                  {"DecayAtThreshold", AtThreshold},
                  {"DecayBranching", Branching},
                  {"DecayIsotropy2", Iso2},
                  {"DecayIsotropy3", Iso3},
                  {"DecayLifetime", Lifetime},
                  {"DecayDalitz", Dalitz},
                  {"DecayBWSpectrum", BWSpectrum},
                  {"DecayAddToEvent", AddToEvent}});
}
