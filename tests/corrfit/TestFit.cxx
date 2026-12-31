#include "../femto/TestCommon.h"
#include "CorrFit1DCFGauss.h"
#include "CorrFit3DCFGauss.h"
#include "Femto1DCF.h"
#include "Femto3DCF.h"
#include <TH3.h>

namespace {
  constexpr double hbarc = .1973269804;
  class Fit1D : public Hal::CorrFit1DCF_Gauss {
  public:
    using Hal::CorrFit::SetFitOrder;
  };
  class Fit3D : public Hal::CorrFit3DCF_Gauss {
  public:
    using Hal::CorrFit::SetFitOrder;
  };
  void Bin(TH1& num, TH1& den, int index, double value, double count) {
    den.SetBinContent(index, count);
    den.SetBinError(index, std::sqrt(count));
    num.SetBinContent(index, count * value);
    num.SetBinError(index, std::sqrt(count * value));
  }
  void One(bool prf, bool fixed, bool reorder) {
    constexpr double r = 3.4, lambda = .63, norm = 1.12;
    const auto frame = prf ? Hal::Femto::EKinematics::kPRF : Hal::Femto::EKinematics::kLCMS;
    Hal::Femto1DCF cf("fit", 40, 0., .24, frame);
    auto& n = *cf.GetNum();
    auto& d = *cf.GetDen();
    for (int i = 1; i <= n.GetNbinsX(); ++i) {
      const double q = n.GetBinCenter(i) * (prf ? 2. : 1.);
      Bin(n, d, i, norm * (1. + lambda * std::exp(-std::pow(q * r / hbarc, 2))), 20000 + 100 * i);
    }
    Fit1D fit;
    fit.SetCalculationOption(Hal::CorrFit::kSimple);
    fit.SetMinimizedFunc(Hal::CorrFit::kChi2);
    fit.SetMinimizer(Hal::CorrFit::kMinuitMigrad);
    fit.SetRange(0., .24);
    fit.SetRLimits(1., 6.);
    fit.SetLambdaLimits(.1, .95);
    fit.SetNormLimits(.8, 1.4);
    if (fixed) fit.FixParameter(fit.LambdaID(), lambda);
    if (reorder) fit.SetFitOrder({fit.LambdaID(), fit.NormID(), fit.RadiusID()});
    cf.Fit(&fit);
    NEAR(fit.GetRadius(), r, .035);
    NEAR(fit.GetLambda(), lambda, fixed ? 1e-10 : .015);
    NEAR(fit.GetNorm(), norm, .008);
    CHECK(std::isfinite(fit.GetChiSquare()));
    CHECK(fit.GetChiSquare() < 1.);
  }
  void Three() {
    constexpr double ro = 2.3, rs = 3.2, rl = 4.4, lambda = .68, norm = 1.08;
    Hal::Femto3DCF cf("fit3", 12, 0., .24, 14, 0., .28, 16, 0., .32, Hal::Femto::EKinematics::kLCMS);
    auto& n = *static_cast<TH3*>(cf.GetNum());
    auto& d = *static_cast<TH3*>(cf.GetDen());
    for (int i = 1; i <= n.GetNbinsX(); ++i)
      for (int j = 1; j <= n.GetNbinsY(); ++j)
        for (int k = 1; k <= n.GetNbinsZ(); ++k) {
          double x = n.GetXaxis()->GetBinCenter(i), y = n.GetYaxis()->GetBinCenter(j), z = n.GetZaxis()->GetBinCenter(k);
          double v = norm * (1. + lambda * std::exp(-(x * x * ro * ro + y * y * rs * rs + z * z * rl * rl) / (hbarc * hbarc)));
          Bin(n, d, n.GetBin(i, j, k), v, 25000 + 100 * i + 50 * j + 25 * k);
        }
    Fit3D fit;
    fit.SetCalculationOption(Hal::CorrFit::kSimple);
    fit.SetMinimizedFunc(Hal::CorrFit::kChi2);
    fit.SetMinimizer(Hal::CorrFit::kMinuitMigrad);
    fit.SetFuncRange(0., .24, 0., .28, 0., .32);
    fit.SetRadiusLimits(1., 6.);
    fit.SetLambdaLimits(.1, .95);
    fit.SetNormLimits(.8, 1.4);
    fit.SetFitOrder({fit.RlongID(), fit.LambdaID(), fit.NormID(), fit.RoutID(), fit.RsideID()});
    cf.Fit(&fit);
    NEAR(fit.GetRout(), ro, .05);
    NEAR(fit.GetRside(), rs, .05);
    NEAR(fit.GetRlong(), rl, .05);
    NEAR(fit.GetLambda(), lambda, .02);
    NEAR(fit.GetNorm(), norm, .008);
    CHECK(std::isfinite(fit.GetChiSquare()) && fit.GetChiSquare() < 2.);
  }
}  // namespace
int main(int argc, char** argv) {
  return RunTests(argc,
                  argv,
                  {{"Gaussian1D", [] { One(false, false, false); }},
                   {"Gaussian1DPRF", [] { One(true, false, false); }},
                   {"GaussianFixed", [] { One(false, true, false); }},
                   {"GaussianReorder", [] { One(false, false, true); }},
                   {"Gaussian3D", Three}});
}
