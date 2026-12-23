#include "TestUtils.h"
#include <ErrorCalc.h>
#include <TH1.h>
#include <TROOT.h>
#include <complex>
#include <functional>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <vector>

namespace {
  void TestBarlow() {
    Hal::ErrorCalc c("barlow", 10, 1);
    c.AddSysError("a", 13);
    c.AddSysError("b", 14, 1);
    NEAR(c.BarlowTest(), 5, 1e-12);
    NEAR(c.GetSysError("a"), 3, 1e-12);
    NEAR(c.GetSysError("b"), 4, 1e-12);
    NEAR(c.GetTotalSysError(), 5, 1e-12);
    Hal::ErrorCalc d("barlow2", 10, 1);
    d.AddSysError("a", 13, 2);
    NEAR(d.BarlowTest(), std::sqrt(6.0), 1e-12);
  }
}  // namespace

int main(int argc, char** argv) {
  gROOT->SetBatch(kTRUE);
  TH1::AddDirectory(kFALSE);
  const std::map<std::string, std::function<void()>> tests = {
    {"Barlow", TestBarlow},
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
