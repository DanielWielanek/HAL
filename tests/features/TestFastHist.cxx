#include "TestUtils.h"
#include <FastHist.h>
#include <TH1.h>
#include <TH1D.h>
#include <TH2D.h>
#include <TH3D.h>
#include <TROOT.h>
#include <complex>
#include <functional>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <vector>

namespace {
  void TestFastHist() {
    // Binary-exact widths avoid testing rounding conventions at ambiguous edges.
    Hal::FastHist1D h("fast1", "", 6, -1.0, 2.0);
    TH1D root("root1", "", 6, -1.0, 2.0);
    for (int i = 0; i <= 7; ++i) {
      NEAR(h.GetBinCenterX(i), root.GetBinCenter(i), 1e-12);
      const double x = root.GetBinCenter(i);
      CHECK(h.FindBin(x) == root.FindFixBin(x));
      h.Fill(x, i + 1.0);
      root.Fill(x, i + 1.0);
    }
    for (int i = 0; i <= 7; ++i)
      NEAR(h.GetBinContent(i), root.GetBinContent(i), 0);
    CHECK(h.FindBin(-1.0) == 1);
    CHECK(h.FindBin(2.0) == 7);
    CHECK(h.FindBin(std::numeric_limits<double>::quiet_NaN()) == 7);
    CHECK(h.FindBin(std::numeric_limits<double>::infinity()) == 7);
    CHECK(h.FindBin(-std::numeric_limits<double>::infinity()) == 0);
    CHECK(h.FindBin(1e100) == 7);
    h.LabelizeAxis({"a", "b", "c"});
    std::unique_ptr<TH1> labeled(h.GetTH1());
    CHECK(labeled->GetNbinsX() == 3);
    CHECK(std::string(labeled->GetXaxis()->GetBinLabel(3)) == "c");

    Hal::FastHist2D h2("fast2", "", 3, -1, 2, 4, 0, 2);
    TH2D r2("root2", "", 3, -1, 2, 4, 0, 2);
    for (int x = 0; x <= 4; ++x)
      for (int y = 0; y <= 5; ++y) {
        const double X = r2.GetXaxis()->GetBinCenter(x), Y = r2.GetYaxis()->GetBinCenter(y);
        const double w = 1 + x * 10 + y;
        h2.Fill(X, Y, w);
        r2.Fill(X, Y, w);
        NEAR(h2.GetBinCenterY(y), Y, 1e-12);
      }
    for (int x = 0; x <= 4; ++x)
      for (int y = 0; y <= 5; ++y)
        NEAR(h2.GetBinContent(x, y), r2.GetBinContent(x, y), 0);
    h2.LabelizeAxisY({"a", "b"});
    std::unique_ptr<TH1> l2(h2.GetTH1());
    CHECK(l2->GetNbinsY() == 2);

    Hal::FastHist3D h3("fast3", "", 2, 0, 1, 3, -1, 2, 4, 0, 2);
    TH3D r3("root3", "", 2, 0, 1, 3, -1, 2, 4, 0, 2);
    for (int x = 0; x <= 3; ++x)
      for (int y = 0; y <= 4; ++y)
        for (int z = 0; z <= 5; ++z) {
          const double X = r3.GetXaxis()->GetBinCenter(x), Y = r3.GetYaxis()->GetBinCenter(y), Z = r3.GetZaxis()->GetBinCenter(z);
          const double w = 1 + x * 100 + y * 10 + z;
          h3.Fill(X, Y, Z, w);
          r3.Fill(X, Y, Z, w);
          NEAR(h3.GetBinCenterX(x), X, 1e-12);
          NEAR(h3.GetBinCenterZ(z), Z, 1e-12);
        }
    for (int x = 0; x <= 3; ++x)
      for (int y = 0; y <= 4; ++y)
        for (int z = 0; z <= 5; ++z)
          NEAR(h3.GetBinContent(x, y, z), r3.GetBinContent(x, y, z), 0);
    h3.LabelizeAxisZ({"a", "b"});
    std::unique_ptr<TH1> l3(h3.GetTH1());
    CHECK(l3->GetNbinsZ() == 2);
  }
}  // namespace

int main(int argc, char** argv) {
  gROOT->SetBatch(kTRUE);
  TH1::AddDirectory(kFALSE);
  const std::map<std::string, std::function<void()>> tests = {
    {"FastHist", TestFastHist},
  };
  if (argc != 2 || !tests.count(argv[1])) {
    std::cerr << "Unknown test; choose one CTest case\n";
    return 2;
  }
  try {
    tests.at(argv[1])();
    std::cout << "PASS " << argv[1] << '\n';
    return 0;
  } catch (const std::exception& e) {
    std::cerr << "FAIL " << argv[1] << ": " << e.what() << '\n';
    return 1;
  }
}
