#include "TestUtils.h"
#include <ShIndexes.h>
#include <ShMath.h>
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
  void TestSHIndexes() {
    for (int L : {0, 1, 3, 10}) {
      Hal::Sh::Indexes full(L);
      Hal::Sh::IndexesShort half(L);
      CHECK(full.GetMaxJM() == (L + 1) * (L + 1));
      CHECK(half.GetMaxJM() == (L + 1) * (L + 2) / 2);
      for (int l = 0; l <= L; ++l) {
        for (int m = -l; m <= l; ++m) {
          const int expected = l * l + l + m;
          CHECK(full.GetIndex(l, m) == expected);
          CHECK(full.GetElsi(expected) == l);
          CHECK(full.GetEmsi(expected) == m);
          if (m >= 0) {
            const int k = l * (l + 1) / 2 + m;
            CHECK(half.GetIndex(l, m) == k);
            CHECK(half.GetElsi(k) == l);
            CHECK(half.GetEmsi(k) == m);
          }
        }
      }
    }
    Hal::Sh::IndexesShort s(3);
    s.Resize(0);
    CHECK(s.GetMaxJM() == 1);
    CHECK(s.GetIndex(0, 0) == 0);
  }

  void TestSHMath() {
    Hal::Sh::YlmMath sh;
    const double pi = std::acos(-1.0);
    NEAR(sh.Ylm(0, 0, 0.6, 0.4).real(), 1 / std::sqrt(4 * pi), 1e-12);
    for (double theta : {0.36, 0.72, 1.14, 1.53, 2.1, 2.64}) {
      const double phi = 0.73;
      auto* all        = sh.YlmUpToL(10, std::cos(theta), phi);
      for (int l = 0; l <= 10; ++l) {
        double norm = 0;
        for (int m = -l; m <= l; ++m) {
          const auto y = sh.Ylm(l, m, theta, phi);
          NEAR(std::abs(y - all[l * l + l + m]), 0, 1e-9);
          if (m >= 0) {
            // C++17 normalized spherical Legendre function includes Condon-Shortley phase.
            const auto expect = std::sph_legendre(l, m, theta) * std::complex<double>(std::cos(m * phi), std::sin(m * phi));
            NEAR(std::abs(y - expect), 0, 1e-9);
            const double sign = m % 2 ? -1.0 : 1.0;
            NEAR(std::abs(sh.Ylm(l, -m, theta, phi) - sign * std::conj(y)), 0, 1e-9);
          }
          norm += std::norm(y);
        }
        NEAR(norm, (2 * l + 1) / (4 * pi), 1e-9);
      }
    }
  }
}  // namespace

int main(int argc, char** argv) {
  gROOT->SetBatch(kTRUE);
  TH1::AddDirectory(kFALSE);
  const std::map<std::string, std::function<void()>> tests = {
    {"SHIndexes", TestSHIndexes},
    {"SHMath", TestSHMath},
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
