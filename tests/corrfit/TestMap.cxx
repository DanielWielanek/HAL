#include "../femto/TestCommon.h"
#include "Array.h"
#include "CorrFitFunctor.h"
#include "CorrFitInfo.h"
#include "CorrFitMapRebin.h"
#include "CorrFitParamsSetup.h"
#include "Femto1DCF.h"
#include "Femto3DCF.h"
#include <TFile.h>
#include <TH3.h>
#include <TTree.h>
#include <vector>

namespace {
  void WriteGrid(bool fixed) {
    TFile file("grid.root", "RECREATE");
    CHECK(!file.IsZombie());
    Hal::CorrFitInfo info;
    Hal::CorrFitParamsSetup conf(3);
    conf.SetParameter(0, 0.1, 0.3, 3, "x");
    conf.SetParameter(1, 1.1, fixed ? 1.1 : 1.9, fixed ? 1 : 5, "y");
    conf.SetParameter(2, 2.1, 2.7, 7, "z");
    info.SetSetup(conf);
    info.SetCf(new Hal::Femto1DCF("cf", 3, 0., .3));
    CHECK(info.Write("Info") > 0);
    Hal::Array_1<Float_t> row(3);
    auto* p = &row;
    TTree tree("map", "map");
    CHECK(tree.Branch("data", &p));
    for (int i = 0; i < 3; ++i)
      for (int j = 0; j < (fixed ? 1 : 5); ++j)
        for (int k = 0; k < 7; ++k) {
          for (int q = 0; q < 3; ++q)
            row[q] = 1000 * i + 100 * j + 10 * k + q;
          CHECK(tree.Fill() > 0);
        }
    CHECK(tree.Write() > 0);
  }
  void Grid(bool fixed) {
    WriteGrid(fixed);
    Hal::CorrFitFunctor map("grid.root");
    CHECK(map.GetNParams() == 3);
    for (int i = 0; i < 3; ++i)
      for (int j = 0; j < (fixed ? 1 : 5); ++j)
        for (int k = 0; k < 7; ++k) {
          // Decimal steps intentionally exercise floating roundoff; z is fastest.
          double p[] = {.1 + .1 * i, 1.1 + .2 * j, 2.1 + .1 * k};
          auto* row  = map.GetData(p);
          CHECK(row && row->GetSize() == 3);
          for (int q = 0; q < 3; ++q)
            NEAR(row->Get(q), 1000 * i + 100 * j + 10 * k + q, 0.);
        }
  }
  double D(int x, int y, int z) { return 1 + 2 * x + 3 * y + 5 * z; }
  double C(int entry, int x, int y, int z) { return 1 + entry * .5 + x * .2 + y * .03 + z * .007; }
  void WriteRebin(bool dim3) {
    TFile file("rebin_input.root", "RECREATE");
    CHECK(!file.IsZombie());
    Hal::CorrFitInfo info;
    Hal::CorrFitParamsSetup setup(1);
    setup.SetParameter(0, 0., 2., 3, "R");
    info.SetSetup(setup);
    const int nx = 6, ny = dim3 ? 4 : 1, nz = dim3 ? 8 : 1;
    Hal::DividedHisto1D* cf = dim3
                                ? static_cast<Hal::DividedHisto1D*>(new Hal::Femto3DCF("cf", nx, 0., .6, ny, 0., .4, nz, 0., .8))
                                : static_cast<Hal::DividedHisto1D*>(new Hal::Femto1DCF("cf", nx, 0., .6));
    info.SetCf(cf);
    for (int x = 0; x < nx; ++x)
      for (int y = 0; y < ny; ++y)
        for (int z = 0; z < nz; ++z) {
          double d = D(x, y, z);
          if (dim3)
            static_cast<TH3*>(cf->GetDen())->SetBinContent(x + 1, y + 1, z + 1, d);
          else
            cf->GetDen()->SetBinContent(x + 1, d);
        }
    // Flow bins deliberately nonzero: incorrect ROOT indexing must fail.
    cf->GetDen()->SetBinContent(0, 10000);
    CHECK(info.Write("Info") > 0);
    Hal::Array_1<Float_t> row(nx * ny * nz);
    auto* p = &row;
    TTree tree("map", "map");
    CHECK(tree.Branch("data", &p));
    for (int e = 0; e < 3; ++e) {
      int index = 0;
      for (int x = 0; x < nx; ++x)
        for (int y = 0; y < ny; ++y)
          for (int z = 0; z < nz; ++z)
            row[index++] = C(e, x, y, z);
      CHECK(tree.Fill() > 0);
    }
    CHECK(tree.Write() > 0);
  }
  void Rebin(bool dim3) {
    WriteRebin(dim3);
    Hal::CorrFitMapRebin rebin("rebin_input.root", 2);
    if (dim3) rebin.SetRebin3D(2, 2, 4);
    CHECK(rebin.Compress("rebin_output.root"));
    // Three entries, incidentally testing progress reporting for <100 entries.
    TFile file("rebin_output.root", "READ");
    CHECK(!file.IsZombie());
    auto* tree = file.Get<TTree>("map");
    CHECK(tree && tree->GetEntries() == 3);
    auto* info = file.Get<Hal::CorrFitInfo>("Info");
    CHECK(info && info->GetCf());
    auto* cf = dynamic_cast<Hal::DividedHisto1D*>(info->GetCf());
    CHECK(cf);
    const int ny = dim3 ? 2 : 1, nz = dim3 ? 2 : 1;
    CHECK(cf->GetDen()->GetNbinsX() == 3);
    if (dim3) CHECK(cf->GetDen()->GetNbinsY() == ny && cf->GetDen()->GetNbinsZ() == nz);
    Hal::Array_1<Float_t>* row = nullptr;
    CHECK(tree->SetBranchAddress("data", &row) >= 0);
    for (int e = 0; e < 3; ++e) {
      CHECK(tree->GetEntry(e) > 0 && row && row->GetSize() == 3 * ny * nz);
      int index = 0;
      for (int x = 0; x < 3; ++x)
        for (int y = 0; y < ny; ++y)
          for (int z = 0; z < nz; ++z) {
            double sum = 0, den = 0;
            for (int a = 0; a < 2; ++a)
              for (int b = 0; b < (dim3 ? 2 : 1); ++b)
                for (int c = 0; c < (dim3 ? 4 : 1); ++c) {
                  const int px = x * 2 + a, py = y * 2 + b, pz = z * 4 + c;
                  const double w = D(px, py, pz);
                  den += w;
                  sum += w * C(e, px, py, pz);
                }
            NEAR(row->Get(index++), sum / den, 3e-6);
          }
    }
    tree->ResetBranchAddresses();
    delete row;
  }
  void InfoCopy() {
    Hal::CorrFitInfo a;
    a.SetCf(new Hal::Femto1DCF("cf", 3, 0., .3));
    a.SetPairFile("pairs.root");
    a.SetMacroText("macro");
    a.MarkAsVertical();
    Hal::CorrFitParamsSetup setup(1);
    setup.SetParameter(0, 1., 3., 5, "R");
    a.SetSetup(setup);
    Hal::CorrFitInfo b(a);
    CHECK(b.GetCf() != a.GetCf());
    CHECK(b.GetPairFile() == "pairs.root" && b.GetMacroText() == "macro" && b.IsVertical());
    CHECK(b.GetSetup().GetNPoints(0) == 5);
  }
}  // namespace
int main(int argc, char** argv) {
  return RunTests(argc,
                  argv,
                  {{"MapGrid", [] { Grid(false); }},
                   {"MapFixed", [] { Grid(true); }},
                   {"MapRebin1D", [] { Rebin(false); }},
                   {"MapRebin3D", [] { Rebin(true); }},
                   {"MapInfoCopy", InfoCopy}});
}
