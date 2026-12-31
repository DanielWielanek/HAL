#include "ComplexTrack.h"
#include "Const.h"
#include "Femto1DCF.h"
#include "Femto3DCFQinv.h"
#include "FemtoConst.h"
#include "FemtoFastCut.h"
#include "FemtoFreezeoutGenerator.h"
#include "FemtoPairKinematics.h"
#include "FemtoSHCF.h"
#include "FemtoSourceModelGauss.h"
#include "FemtoWeightGeneratorBasic.h"
#include "McTrack.h"
#include "Reference.h"
#include "TestCommon.h"
#include "TwoTrack.h"
#include <TFile.h>
#include <TH1D.h>
#include <TH3D.h>
#include <array>
#include <limits>
#include <random>
namespace {
  constexpr double pi = 3.14159265358979323846;
  class InjectPair : public Hal::FemtoPairPRF {
  public:
    void Q(double x, double y, double z, double t) {
      fX = x;
      fY = y;
      fZ = z;
      fT = t;
    }
    void ComplexMode(bool im) {
      fMode = im ? kComplexIm : kComplexRe;
      SetMass(.13957, .49368);
    }
  };
  void Compute(Hal::FemtoPair& p, ref::Bg bg) {
    switch (bg) {
      case ref::Bg::Rotated: p.Compute_Rotated(); break;
      case ref::Bg::Hemisphere: p.Compute_Hemisphere(); break;
      case ref::Bg::Mixed: p.Compute_Mixed(); break;
      default: p.Compute(); break;
    }
  }
  void PairKinematics(bool id, ref::Frame frame) {
    std::unique_ptr<Hal::FemtoPair> pair;
    if (frame == ref::Frame::LCMS)
      pair = std::make_unique<Hal::FemtoPairLCMS>();
    else
      pair = std::make_unique<Hal::FemtoPairPRF>();
    std::mt19937 rng(24913);
    std::uniform_real_distribution<double> u(-1., 1.);
    for (int i = 0; i < 500; ++i) {
      auto a = ref::P(u(rng), u(rng), u(rng), .13957);
      auto b = ref::P(u(rng), u(rng), u(rng), id ? .13957 : .49368);
      pair->SetMomenta(a, b);
      for (auto bg : {ref::Bg::Perfect, ref::Bg::Mixed, ref::Bg::Rotated, ref::Bg::Hemisphere}) {
        auto q = ref::Momentum(a, b, frame, bg);
        Compute(*pair, bg);
        NEAR(pair->GetX(), q.out, 1e-10);
        NEAR(pair->GetY(), q.side, 1e-10);
        NEAR(pair->GetZ(), q.lon, 1e-10);
        NEAR(pair->GetT(), q.scalar, 1e-10);
      }
    }
  }
  void Quantum() {
    Hal::FemtoPairPRF p;
    Hal::FemtoWeightGeneratorBasic weight;
    std::mt19937 rng(778);
    std::uniform_real_distribution<double> u(-1., 1.);
    for (int pid : {211, 2212}) {
      double mass = pid == 211 ? .13957 : .93827;
      weight.SetPairType(Hal::Femto::PidToPairType(pid, pid));
      for (int i = 0; i < 300; ++i) {
        auto a = ref::P(u(rng), u(rng), u(rng), mass);
        auto b = ref::P(u(rng), u(rng), u(rng), mass);
        TLorentzVector x(4 * u(rng), 4 * u(rng), 4 * u(rng), 2 * u(rng));
        TLorentzVector y(4 * u(rng), 4 * u(rng), 4 * u(rng), 2 * u(rng));
        p.SetTrueMomenta(a, b);
        p.SetFreezeoutCoord1(x.X(), x.Y(), x.Z(), x.T());
        p.SetFreezeoutCoord2(y.X(), y.Y(), y.Z(), y.T());
        double bos = ref::BoseWeight(a, b, x, y);
        NEAR(weight.GenerateWeight(&p), pid == 211 ? bos : 1. - .5 * (bos - 1.), 2e-10);
      }
    }
  }
  void Gaussian() {
    // Analytic injected CF, no random fluctuation and no HAL weight formula.
    Hal::Femto1DCF cf("gauss", 40, 0., .4, Hal::Femto::EKinematics::kLCMS);
    InjectPair p;
    p.UseAbs();
    cf.GetNum()->Sumw2();
    cf.GetDen()->Sumw2();
    TH1D n("expected_n", "", 40, 0., .4), d("expected_d", "", 40, 0., .4);
    n.Sumw2();
    d.Sumw2();
    for (int i = 1; i <= 40; ++i) {
      double q = n.GetBinCenter(i), w = 1. + .65 * std::exp(-std::pow(3.2 * q / .19732698, 2));
      p.Q(q, 0, 0, q);
      for (int j = 0; j < 20 + i; ++j) {
        p.SetWeight(w);
        cf.FillNumObj(&p);
        n.Fill(q, w);
        p.SetWeight(1);
        cf.FillDenObj(&p);
        d.Fill(q);
      }
    }
    Compare(*cf.GetNum(), n);
    Compare(*cf.GetDen(), d);
    auto ratio = std::unique_ptr<TH1>(cf.GetHist(false));
    n.Divide(&d);
    Compare(*ratio, n);
    cf.SetNorm(.305, .395);
    auto norm    = std::unique_ptr<TH1>(cf.GetHist(true));
    double scale = d.Integral(31, 40) / cf.GetNum()->Integral(31, 40);
    n.Scale(scale);
    Compare(*norm, n);
    TFile f("comparison.root", "RECREATE");
    ratio->Write("hal_cf");
    norm->Write("hal_normalized");
    n.Write("reference_normalized");
  }
  void FastPhi() {
    Hal::FemtoPairLCMS p;
    Hal::FemtoFastCutPhi cut;
    auto rad = [](double deg) { return deg * pi / 180.; };
    cut.AddCutBin(rad(170), rad(190));
    cut.Init(&p);
    for (auto deg : {169., 171., 175., 179., 181., 185., 189., 191., -175., 0.}) {
      double a = rad(deg);
      p.SetMomenta(ref::P(std::cos(a), std::sin(a), .2, .14), ref::P(.4 * std::cos(a), .4 * std::sin(a), .1, .14));
      double wrapped = std::remainder(deg, 360.);
      CHECK(cut.GetBin() == ((std::abs(wrapped) > 170) ? 0 : -1));
      // Both momenta parallel, first larger, so the rotated sum points the same way.
      CHECK(cut.GetBinRotated() == cut.GetBin());
      CHECK(cut.GetBinHemisphere() == cut.GetBin());
    }
    // With reaction plane at 30 deg, lab phi 205 is in the accepted bin.
    cut.SetEventPhi(rad(30));
    const double a = rad(205);
    p.SetMomenta(ref::P(std::cos(a), std::sin(a), .2, .14), ref::P(.4 * std::cos(a), .4 * std::sin(a), .1, .14));
    CHECK(cut.GetBin() == 0);
  }
  void QinvScale() {
    Hal::Femto3DCFQinv a("a", 8, 0., .8, 8, 0., .8, 8, 0., .8, Hal::Femto::EKinematics::kLCMS);
    Hal::Femto3DCFQinv b("b", 8, 0., .8, 8, 0., .8, 8, 0., .8, Hal::Femto::EKinematics::kLCMS);
    InjectPair p;
    p.Q(.15, .16, .17, .2);
    p.SetWeight(2);
    a.FillNumObj(&p);
    p.SetWeight(1);
    a.FillDenObj(&p);
    p.Q(.15, .16, .17, .4);
    p.SetWeight(3);
    b.FillNumObj(&p);
    p.SetWeight(1);
    b.FillDenObj(&p);
    a.AddScaled(b, 4.);
    auto* n = a.GetNum();
    auto* d = a.GetDen();
    int bin = n->FindBin(.15, .16, .17);
    NEAR(n->GetBinContent(bin), 14., 1e-12);
    NEAR(d->GetBinContent(bin), 5., 1e-12);
    auto av = std::unique_ptr<TH3D>(a.GetQinvHist("av"));
    CHECK(av);
    NEAR(av->GetBinContent(bin), (.2 + 4 * .4) / 5., 1e-12);
  }
  void QinvReset() {
    Hal::Femto3DCFQinv a("a", 8, 0., .8, 8, 0., .8, 8, 0., .8, Hal::Femto::EKinematics::kLCMS);
    TH3D h("template", "", 8, 0., .8, 8, 0., .8, 8, 0., .8);
    h.Fill(.15, .16, .17, 100.);
    a.AddNum(&h, "clone");
    InjectPair p;
    p.Q(.15, .16, .17, .25);
    p.SetWeight(1);
    a.FillNumObj(&p);
    auto av = std::unique_ptr<TH3D>(a.GetQinvHist("av"));
    CHECK(av);
    NEAR(av->GetBinContent(h.FindBin(.15, .16, .17)), .25, 1e-12);
  }
  void SHRaw() {
    Hal::FemtoSHCF cf("sh", 2, 4, 0., .4, Hal::Femto::EKinematics::kLCMS);
    InjectPair p;
    const double x = .10, y = .07, z = .05, r = std::sqrt(x * x + y * y + z * z);
    p.Q(x, y, z, r);
    p.SetWeight(2.5);
    cf.FillNumObj(&p);
    p.SetWeight(1);
    cf.FillDenObj(&p);
    int b        = cf.GetNum()->FindBin(r);
    double y00   = 1. / std::sqrt(4 * pi);
    double y11re = -std::sqrt(3. / (8 * pi)) * x / r;
    double y11im = std::sqrt(3. / (8 * pi)) * y / r;  // conjugate Y11
    double y20   = std::sqrt(5. / (16 * pi)) * (3 * z * z / (r * r) - 1.);
    NEAR(cf.GetNum()->GetEntries(), 1, 0);
    NEAR(cf.GetDen()->GetEntries(), 1, 0);
    NEAR(cf.GetNumRe(0, 0)->GetBinContent(b), 2.5 * y00, 1e-12);
    NEAR(cf.GetNumRe(1, 1)->GetBinContent(b), 2.5 * y11re, 1e-12);
    NEAR(cf.GetNumIm(1, 1)->GetBinContent(b), 2.5 * y11im, 1e-12);
    NEAR(cf.GetDenRe(2, 0)->GetBinContent(b), y20, 1e-12);
    NEAR(cf.GetNumIm(0, 0)->GetBinContent(b), 0., 1e-12);
    // l=1,m=1 is raw harmonic index 3 in ordering l*l+l+m.
    NEAR(cf.GetCovNum()[b - 1][0][7], 6.25 * y00 * y11im, 1e-12);
    NEAR(cf.GetCovNum()[b - 1][7][0], 6.25 * y00 * y11im, 1e-12);
    NEAR(cf.GetCovNum()[b - 1][7][7], 6.25 * y11im * y11im, 1e-12);
  }
  void SHBelowRange() {
    Hal::FemtoSHCF cf("sh", 1, 4, .1, .5, Hal::Femto::EKinematics::kLCMS);
    InjectPair p;
    p.Q(.02, .01, .01, .025);
    p.SetWeight(1);
    cf.FillNumObj(&p);
    cf.FillDenObj(&p);
    NEAR(cf.GetNum()->GetBinContent(0), 1., 0);
    NEAR(cf.GetDen()->GetBinContent(0), 1., 0);
    for (int i = 0; i < 4; ++i)
      NEAR(cf.GetCovNum()[i][0][0], 0., 0);
  }
  void SHRebin() {
    Hal::FemtoSHCF cf("sh", 1, 4, 0., .4, Hal::Femto::EKinematics::kLCMS);
    InjectPair p;
    for (double r : {.05, .15, .25, .35}) {
      p.Q(r, 0, 0, r);
      p.SetWeight(2);
      cf.FillNumObj(&p);
      p.SetWeight(1);
      cf.FillDenObj(&p);
    }
    cf.Rebin(2);
    CHECK(cf.GetNum()->GetNbinsX() == 2);
    CHECK(cf.GetDen()->GetNbinsX() == 2);
    CHECK(cf.GetNumRe(0, 0)->GetNbinsX() == 2);
    NEAR(cf.GetNum()->GetEntries(), 4, 0);
    for (int b = 1; b <= 2; ++b) {
      NEAR(cf.GetNum()->GetBinContent(b), 2., 0);
      NEAR(cf.GetNumRe(0, 0)->GetBinContent(b), 4. / std::sqrt(4 * pi), 1e-12);
      NEAR(cf.GetCovNum()[b - 1][0][0], 8. / (4 * pi), 1e-12);
    }
  }
  void SHSolver() {
    Hal::FemtoSHCF cf("sh", 2, 2, 0., .4, Hal::Femto::EKinematics::kLCMS);
    InjectPair p;
    // Midpoint grid in cos(theta), uniform phi. Weight = 1+0.25 P2.
    for (double r : {.10, .30})
      for (int it = 0; it < 32; ++it)
        for (int ip = 0; ip < 64; ++ip) {
          double c = -1. + (it + .5) * 2. / 32, phi = (ip + .5) * 2 * pi / 64, s = std::sqrt(1 - c * c);
          p.Q(r * s * std::cos(phi), r * s * std::sin(phi), r * c, r);
          p.SetWeight(1);
          cf.FillDenObj(&p);
          p.SetWeight(1. + .25 * (3 * c * c - 1.) / 2.);
          cf.FillNumObj(&p);
        }
    cf.RecalculateCF(-1, false, true);
    CHECK(cf.GetCFRe(0, 0));
    CHECK(cf.GetCFRe(2, 0));
    for (int b = 1; b <= 2; ++b) {
      NEAR(cf.GetCFRe(0, 0)->GetBinContent(b), 1., .006);
      NEAR(cf.GetCFRe(2, 0)->GetBinContent(b), .25 / std::sqrt(5.), .006);
      for (int l = 1; l <= 2; ++l)
        for (int m = 0; m <= l; ++m) {
          if (l != 2 || m != 0) NEAR(cf.GetCFRe(l, m)->GetBinContent(b), 0., .006);
          NEAR(cf.GetCFIm(l, m)->GetBinContent(b), 0., .006);
        }
    }
  }
  void SHMerge() {
    Hal::FemtoSHCF full("full", 2, 4, 0., .4, Hal::Femto::EKinematics::kLCMS);
    Hal::FemtoSHCF a("a", 2, 4, 0., .4, Hal::Femto::EKinematics::kLCMS);
    Hal::FemtoSHCF b("b", 2, 4, 0., .4, Hal::Femto::EKinematics::kLCMS);
    InjectPair p;
    for (int i = 0; i < 80; ++i) {
      double r = .025 + .1 * (i % 4), phi = i * .71, c = -.95 + 1.9 * (i % 19) / 18., st = std::sqrt(1 - c * c);
      p.Q(r * st * std::cos(phi), r * st * std::sin(phi), r * c, r);
      auto& part = i % 2 ? a : b;
      p.SetWeight(1. + .01 * i);
      full.FillNumObj(&p);
      part.FillNumObj(&p);
      p.SetWeight(1.);
      full.FillDenObj(&p);
      part.FillDenObj(&p);
    }
    a.Add(&b);
    Compare(*a.GetNum(), *full.GetNum());
    Compare(*a.GetDen(), *full.GetDen());
    for (int l = 0; l <= 2; ++l)
      for (int m = 0; m <= l; ++m) {
        Compare(*a.GetNumRe(l, m), *full.GetNumRe(l, m));
        Compare(*a.GetNumIm(l, m), *full.GetNumIm(l, m));
        Compare(*a.GetDenRe(l, m), *full.GetDenRe(l, m));
        Compare(*a.GetDenIm(l, m), *full.GetDenIm(l, m));
      }
    for (int k = 0; k < 4; ++k)
      for (int i = 0; i < 18; ++i)
        for (int j = 0; j < 18; ++j) {
          NEAR(a.GetCovNum()[k][i][j], full.GetCovNum()[k][i][j], 1e-10);
          NEAR(a.GetCovDen()[k][i][j], full.GetCovDen()[k][i][j], 1e-10);
        }
  }
  void SHAnisotropic(bool imaginary, bool acceptance) {
    Hal::FemtoSHCF cf("sh", 2, 2, 0., .4, Hal::Femto::EKinematics::kLCMS);
    InjectPair p;
    for (double r : {.10, .30})
      for (int it = 0; it < 32; ++it)
        for (int ip = 0; ip < 64; ++ip) {
          double c = -1. + (it + .5) * 2. / 32, phi = (ip + .5) * 2 * pi / 64, s = std::sqrt(1 - c * c);
          p.Q(r * s * std::cos(phi), r * s * std::sin(phi), r * c, r);
          double anis = acceptance ? (3 * c * c - 1.) / 2. : (1 - c * c) * (imaginary ? std::sin(2 * phi) : std::cos(2 * phi));
          int n       = acceptance && std::cos(2 * phi) > 0 ? 3 : 1;
          for (int k = 0; k < n; ++k) {
            p.SetWeight(1);
            cf.FillDenObj(&p);
            p.SetWeight(1. + .25 * anis);
            cf.FillNumObj(&p);
          }
        }
    cf.RecalculateCF(-1, false, true);
    for (int b = 1; b <= 2; ++b) {
      NEAR(cf.GetCFRe(0, 0)->GetBinContent(b), 1., .008);
      NEAR(cf.GetCFRe(2, 0)->GetBinContent(b), acceptance ? .25 / std::sqrt(5.) : 0., .008);
      NEAR(cf.GetCFRe(2, 2)->GetBinContent(b), !acceptance && !imaginary ? .25 * std::sqrt(2. / 15.) : 0., .008);
      NEAR(cf.GetCFIm(2, 2)->GetBinContent(b), !acceptance && imaginary ? -.25 * std::sqrt(2. / 15.) : 0., .008);
    }
  }
  void PairUnmatched(bool im) {
    InjectPair p;
    p.ComplexMode(im);
    Hal::McTrack a, b;
    a.SetMomentum(.3, .4, .5, .9);
    b.SetMomentum(.1, .2, .3, .8);
    a.SetPdg(211);
    b.SetPdg(321);
    a.SetFreezeoutPosition(1, 2, 3, 4);
    b.SetFreezeoutPosition(5, 6, 7, 8);
    Hal::ComplexTrack x, y;
    x.SetMomentum(.7, .1, .2, 1.);
    y.SetMomentum(.5, .4, .3, 1.);
    x.SetImgTrack(&a);
    y.SetImgTrack(&b);
    Hal::TwoTrack pair;
    pair.FastBuild(&x, &y);
    p.Build(&pair);
    NEAR(p.TruePx1(), .3, 1e-8);
    CHECK(p.GetPdg1() == 211 && p.GetPdg2() == 321);
    NEAR(p.GetX1(), 1., 0.);
    NEAR(p.GetX2(), 5., 0.);
    y.SetImgTrack(nullptr);
    p.Build(&pair);
    NEAR(p.TruePx1(), x.GetPx(), 1e-8);
    NEAR(p.TruePx2(), y.GetPx(), 1e-8);
    CHECK(p.GetPdg1() == Hal::Const::DummyPID() && p.GetPdg2() == Hal::Const::DummyPID());
    CHECK(std::abs(p.GetX1() - p.GetX2()) > 100.);
  }
  void Freezeout(bool prf) {
    Hal::FemtoSourceModelGauss3D model;
    model.SetOutRadius(2.);
    model.SetSideRadius(3.);
    model.SetLongRadius(4.);
    std::unique_ptr<Hal::FemtoFreezeoutGenerator> gen;
    if (prf)
      gen = std::make_unique<Hal::FemtoFreezeoutGeneratorPRF>(model);
    else
      gen = std::make_unique<Hal::FemtoFreezeoutGeneratorLCMS>(model);
    CHECK(gen->Init());
    gen->GetSourceModel()->SetSeed(123456);
    Hal::FemtoPairPRF p;
    auto a = ref::P(.35, .25, .55, .13957), b = ref::P(.12, -.07, .23, .49368);
    p.SetTrueMomenta(a, b);
    for (int i = 0; i < 32; ++i) {
      gen->GenerateFreezeoutCooordinates(&p);
      auto* sample = gen->GetSourceModel();
      TLorentzVector delta(p.GetX1() - p.GetX2(), p.GetY1() - p.GetY2(), p.GetZ1() - p.GetZ2(), p.GetT1() - p.GetT2());
      auto total = a + b;
      double phi = total.Phi();
      double bz  = total.Pz() / total.E();
      delta.Boost(0, 0, -bz);
      total.Boost(0, 0, -bz);
      delta.RotateZ(-phi);
      if (prf) delta.Boost(-total.Pt() / total.E(), 0, 0);
      NEAR(delta.X(), sample->GetROut(), 1e-9);
      NEAR(delta.Y(), sample->GetRSide(), 1e-9);
      NEAR(delta.Z(), sample->GetRLong(), 1e-9);
      NEAR(delta.T(), 0., 1e-9);
    }
  }
  void PidPN() {
    auto pn = Hal::Femto::PidToPairType(2212, 2112);
    CHECK(pn != Hal::Femto::EPairType::kUnknown);
    CHECK(pn == Hal::Femto::PidToPairType(2112, 2212));
    auto pids = Hal::Femto::PairTypeToPid(pn);
    CHECK((pids.first == 2212 && pids.second == 2112) || (pids.first == 2112 && pids.second == 2212));
  }
}  // namespace
int main(int argc, char** argv) {
  return RunTests(argc,
                  argv,
                  {{"PRF_ID", [] { PairKinematics(true, ref::Frame::PRF); }},
                   {"PRF_NID", [] { PairKinematics(false, ref::Frame::PRF); }},
                   {"LCMS_ID", [] { PairKinematics(true, ref::Frame::LCMS); }},
                   {"LCMS_NID", [] { PairKinematics(false, ref::Frame::LCMS); }},
                   {"QuantumWeight", Quantum},
                   {"GaussianCF", Gaussian},
                   {"FastPhi", FastPhi},
                   {"QinvScale", QinvScale},
                   {"QinvReset", QinvReset},
                   {"SHRaw", SHRaw},
                   {"SHBelowRange", SHBelowRange},
                   {"SHRebin", SHRebin},
                   {"SHSolver", SHSolver},
                   {"PairUnmatchedRe", [] { PairUnmatched(false); }},
                   {"PairUnmatchedIm", [] { PairUnmatched(true); }},
                   {"FreezeoutLCMS", [] { Freezeout(false); }},
                   {"FreezeoutPRF", [] { Freezeout(true); }},
                   {"PidPN", PidPN},
                   {"SHMerge", SHMerge},
                   {"SHSolverRe22", [] { SHAnisotropic(false, false); }},
                   {"SHSolverIm22", [] { SHAnisotropic(true, false); }},
                   {"SHSolverAcceptance", [] { SHAnisotropic(false, true); }}});
}
