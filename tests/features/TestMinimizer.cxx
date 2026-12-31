#include "TestUtils.h"
#include <Math/Functor.h>
#include <Minimizer.h>
#include <TH1.h>
#include <TMatrixD.h>
#include <TROOT.h>
#include <complex>
#include <functional>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <vector>

namespace {
  void TestMinimizerMethod(const char* method, bool correlated) {
    int calls = 0;
    auto chi  = [&](const double* p) {
      ++calls;
      // All evaluations must still happen at grid points.
      for (int i = 0; i < 2; ++i) {
        CHECK(p[i] >= -2 - 1e-10 && p[i] <= 2 + 1e-10);
        NEAR((p[i] + 2) * 2, std::round((p[i] + 2) * 2), 1e-9);
      }
      const double x = p[0] - 1, y = p[1] + 1;
      return correlated ? 1 + (x * x - 2 * x * y + 4 * y * y) / 3 : 1 + x * x / 4 + y * y;
    };
    ROOT::Math::Functor f(chi, 2);
    Hal::Minimizer m;
    m.RealisticErrorEstim(correlated);
    m.SetMinimizerType(method);
    m.SetNDF(1);
    m.UseDiscreteFit();
    m.SetFunction(f);
    // Don't enforce a return value here: numerical behavior is the goal.
    m.SetLimitedVariable(0, "x", 0, 0.5, -2, 2);
    m.SetLimitedVariable(1, "y", 0, 0.5, -2, 2);
    CHECK(m.Minimize());
    CHECK(m.X() != nullptr);
    CHECK(m.Errors() != nullptr);
    NEAR(m.X()[0], 1, 1e-9);
    NEAR(m.X()[1], -1, 1e-9);
    NEAR(m.Errors()[0], 2, 1e-8);
    NEAR(m.Errors()[1], 1, 1e-8);
    CHECK(calls > 0 && calls < 10000);
#ifdef HAL_TEST_COVARIANCE
    if (correlated) {
      CHECK(m.HasCovariance());
      const auto& c = m.GetCovariance();
      CHECK(c.GetNrows() == 2);
      NEAR(c(0, 0), 4, 1e-8);
      NEAR(c(1, 1), 1, 1e-8);
      NEAR(c(0, 1), 1, 1e-8);
      NEAR(c(1, 0), 1, 1e-8);
    }
#endif
    std::cout << method << ": real calls=" << calls << ", NCalls()=" << m.NCalls() << '\n';
  }

  void TestMinimizer() {
    TestMinimizerMethod("scan", false);
    TestMinimizerMethod("ant", false);
  }
#ifdef HAL_TEST_COVARIANCE
  void TestMinimizerCovariance() { TestMinimizerMethod("scan", true); }
#endif
#ifdef HAL_TEST_NELDER_MEAD
  void TestMinimizerNelderMead() { TestMinimizerMethod("nelder-mead", false); }
#endif
}  // namespace

int main(int argc, char** argv) {
  gROOT->SetBatch(kTRUE);
  TH1::AddDirectory(kFALSE);
  const std::map<std::string, std::function<void()>> tests = {
    {"Minimizer", TestMinimizer},
#ifdef HAL_TEST_COVARIANCE
    {"MinimizerCovariance", TestMinimizerCovariance},
#endif
#ifdef HAL_TEST_NELDER_MEAD
    {"MinimizerNelderMead", TestMinimizerNelderMead},
#endif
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
