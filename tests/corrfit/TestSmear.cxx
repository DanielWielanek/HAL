#include "../femto/TestCommon.h"
#include "CorrFit1DSmearing.h"
#include "CorrFitMapKstarRstar.h"
#include "CorrFitSmear1DCF.h"
#include "Femto1DCF.h"
#include <TH2D.h>

namespace {
  void Smear(bool identity, bool transpose, bool constant) {
    constexpr int N = 4;
    Hal::Femto1DCF cf("cf", N, 0., .4, Hal::Femto::EKinematics::kPRF);
    TH2D theo("theo", "", N, 0., .4, 3, 1., 4.);
    TH2D response("response", "", N, 0., .4, N, 0., .4);
    const double d[N] = {10, 20, 40, 80};
    // reco row, sim column. Column-stochastic, nonsymmetric, invertible.
    const double M[N][N] = {{.8, .1, 0., 0.}, {.2, .7, .1, 0.}, {0., .2, .8, .3}, {0., 0., .1, .7}};
    auto m               = [&](int i, int j) { return identity ? double(i == j) : M[i][j]; };
    for (int j = 0; j < N; ++j) {
      cf.GetDen()->SetBinContent(j + 1, d[j]);
      for (int i = 0; i < N; ++i) {
        if (transpose)
          response.SetBinContent(i + 1, j + 1, m(i, j));
        else
          response.SetBinContent(j + 1, i + 1, m(i, j));
      }
      for (int r = 1; r <= 3; ++r)
        theo.SetBinContent(j + 1, r, constant ? 1. : 1. + .4 * r + .2 * j);
    }
    response.SetBinContent(0, 0, 1.);
    response.SetBinContent(N + 1, N + 1, 1.);
    Hal::CorrFitMapKstarRstar map(theo);
    Hal::CorrFit1DSmearing smear;
    smear.SetInvertionAlgo(Hal::SmearAlgoMatrix::EMethod::kNone);
    smear.SetCorrelationFunction(cf);
    smear.SetCorrFitMap(map);
    smear.SetSmearingMap(
      response, transpose ? Hal::CorrFit1DSmearing::ESmearInput::kXrecoYsim : Hal::CorrFit1DSmearing::ESmearInput::kXsimYreco);
    smear.Calculate();
    CHECK(smear.GetMap() && smear.GetMap()->GetHisto() && smear.GetCorrection());
    for (int r = 1; r <= 3; ++r)
      for (int i = 0; i < N; ++i) {
        double num = 0, den = 0;
        for (int j = 0; j < N; ++j) {
          den += m(i, j) * d[j];
          num += m(i, j) * d[j] * theo.GetBinContent(j + 1, r);
        }
        NEAR(smear.GetMap()->GetHisto()->GetBinContent(i + 1, r), num / den, 1e-9);
        NEAR(smear.GetCorrection()->GetBinContent(i + 1, r), theo.GetBinContent(i + 1, r) * den / num, 1e-9);
      }
  }
  void Recalc() {
    Hal::Femto1DCF cf("cf", 6, 0., .6);
    Hal::CorrFitSmear1DCF smear;
    smear.SetCF(cf);
    TH2D old("old", "", 12, 0., .6, 12, 0., .6);
    // Affine function: an interpolator must reproduce it in the interior.
    for (int i = 1; i <= 12; ++i)
      for (int j = 1; j <= 12; ++j)
        old.SetBinContent(i, j, 2. + old.GetXaxis()->GetBinCenter(i) + 3. * old.GetYaxis()->GetBinCenter(j));
    auto res = smear.RecalcSmearMatrix(old);
    CHECK(res.GetNbinsX() == 6 && res.GetNbinsY() == 6);
    for (int i = 2; i <= 5; ++i)
      for (int j = 2; j <= 5; ++j)
        NEAR(res.GetBinContent(i, j), 2. + res.GetXaxis()->GetBinCenter(i) + 3. * res.GetYaxis()->GetBinCenter(j), 1e-6);
  }
}  // namespace
int main(int argc, char** argv) {
  return RunTests(argc,
                  argv,
                  {{"SmearIdentity", [] { Smear(true, false, false); }},
                   {"SmearAsymmetric", [] { Smear(false, false, false); }},
                   {"SmearTranspose", [] { Smear(false, true, false); }},
                   {"SmearConstant", [] { Smear(false, false, true); }},
                   {"RecalcMatrix", Recalc}});
}
