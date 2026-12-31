#include "TestUtils.h"
#include <Array.h>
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
  void TestArray() {
    Hal::Array_1<double> a(3), b(3);
    a[0]   = -3;
    a[1]   = -1;
    a[2]   = -2;
    b[0]   = 4;
    b[1]   = 5;
    b[2]   = 6;
    int ix = -1;
    NEAR(a.FindMax(ix), -1, 0);
    CHECK(ix == 1);
    NEAR(a.FindMin(ix), -3, 0);
    CHECK(ix == 0);
    auto sum = a + b;
    NEAR(sum[0], 1, 0);
    NEAR(sum[1], 4, 0);
    NEAR(a[0], -3, 0);
    NEAR(b[0], 4, 0);
    auto diff = a - b;
    NEAR(diff[2], -8, 0);
    NEAR(a[2], -2, 0);
    auto prod = a * 2.0;
    NEAR(prod[1], -2, 0);
    NEAR(a[1], -1, 0);
    a += a;
    NEAR(a[0], -6, 0);
    a.MakeBigger(5);
    NEAR(a[0], -6, 0);
    NEAR(a[4], 0, 0);
    Hal::Array_2<int> m(2, 3), copy;
    m[1][2] = 9;
    copy    = m;
    m[1][2] = 7;
    CHECK(copy[1][2] == 9);
  }
}  // namespace

int main(int argc, char** argv) {
  gROOT->SetBatch(kTRUE);
  TH1::AddDirectory(kFALSE);
  const std::map<std::string, std::function<void()>> tests = {
    {"Array", TestArray},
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
