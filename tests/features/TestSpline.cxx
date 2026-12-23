#include "TestUtils.h"
#include <Splines.h>
#include <TH1.h>
#include <TH1D.h>
#include <TROOT.h>
#include <complex>
#include <functional>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <vector>

namespace {
  void TestSpline() {
    TH1D h("spline1", "", 8, 0, 4);
    auto poly = [](double x) { return 2 + 3 * x + 4 * x * x; };
    for (int i = 0; i <= 9; ++i) {
      h.SetBinContent(i, poly(h.GetBinCenter(i)));
      h.SetBinError(i, 1);
    }
    Hal::Spline1D s(&h);
    for (int i = 1; i <= 8; ++i)
      NEAR(s.EvalBin(i), h.GetBinContent(i), 1e-8);
    // Interior bins: default edge extrapolation is not specified to be quadratic.
    for (double x = 0.625; x < 3.5; x += 0.125) {
      NEAR(s.Eval(x), poly(x), 1e-8);
      double f = 0, e = 0;
      s.Eval(x, f, e);
      NEAR(f, s.Eval(x), 1e-10);
      NEAR(e, s.GetError(x), 1e-10);
    }
  }
}  // namespace

int main(int argc, char** argv) {
  gROOT->SetBatch(kTRUE);
  TH1::AddDirectory(kFALSE);
  const std::map<std::string, std::function<void()>> tests = {
    {"Spline", TestSpline},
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
