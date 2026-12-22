#include "TestUtils.h"
#include <StdHistExt.h>
#include <TH1.h>
#include <TH1D.h>
#include <TH2D.h>
#include <TROOT.h>
#include <complex>
#include <functional>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <vector>

namespace {
  void TestSmearing() {
    TH1D x("input", "", 2, 0, 2);
    x.SetBinContent(1, 10);
    x.SetBinContent(2, 20);
    x.SetBinError(1, 3);
    x.SetBinError(2, 4);
    TH2D identity("identity", "", 2, 0, 2, 2, 0, 2);
    identity.SetBinContent(1, 1, 1);
    identity.SetBinContent(2, 2, 1);
    std::unique_ptr<TH1D> same(Hal::Std::Hist::SmearHistogram(&x, &identity));
    CHECK(same != nullptr);
    for (int i = 0; i <= 3; ++i) {
      NEAR(same->GetBinContent(i), x.GetBinContent(i), 1e-10);
      NEAR(same->GetBinError(i), x.GetBinError(i), 1e-10);
    }
    // X of the response = truth, Y = reconstruction. Deliberately asymmetric.
    auto fillResponse = [](TH2D& m) {
      m.SetBinContent(1, 1, 8);
      m.SetBinContent(1, 2, 2);
      m.SetBinContent(2, 1, 3);
      m.SetBinContent(2, 2, 7);
    };
    TH2D response("response", "", 2, 0, 2, 2, 0, 2);
    fillResponse(response);
    std::unique_ptr<TH1D> out(Hal::Std::Hist::SmearHistogram(&x, &response));
    CHECK(out != nullptr);
    NEAR(out->GetBinContent(1), 14, 1e-10);
    NEAR(out->GetBinContent(2), 16, 1e-10);
    NEAR(out->GetBinError(1), std::sqrt(7.2), 1e-10);
    NEAR(out->GetBinError(2), std::sqrt(8.2), 1e-10);
    // Independent reconstruction errors. Do not feed the smeared covariance back as diagonal.
    TH1D y("reco", "", 2, 0, 2);
    y.SetBinContent(1, 14);
    y.SetBinContent(2, 16);
    y.SetBinError(1, 2);
    y.SetBinError(2, 3);
    TH2D response2("response2", "", 2, 0, 2, 2, 0, 2);
    fillResponse(response2);
    Option_t rev[] = "rev";
    std::unique_ptr<TH1D> back(Hal::Std::Hist::SmearHistogram(&y, &response2, rev));
    CHECK(back != nullptr);
    NEAR(back->GetBinContent(1), 10, 1e-9);
    NEAR(back->GetBinContent(2), 20, 1e-9);
    NEAR(back->GetBinError(1), std::sqrt(11.08), 1e-9);
    NEAR(back->GetBinError(2), std::sqrt(23.68), 1e-9);
  }
}  // namespace

int main(int argc, char** argv) {
  gROOT->SetBatch(kTRUE);
  TH1::AddDirectory(kFALSE);
  const std::map<std::string, std::function<void()>> tests = {
    {"Smearing", TestSmearing},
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
