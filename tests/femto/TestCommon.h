#pragma once
#include "../HalExtraTestUtils.h"
#include <TH1.h>
#include <TROOT.h>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <string>
inline int RunTests(int argc, char** argv, const std::map<std::string, std::function<void()>>& cases) {
  gROOT->SetBatch(true);
  TH1::AddDirectory(false);
  if (argc != 2 || !cases.count(argv[1])) {
    std::cerr << "Unknown test case\n";
    return 2;
  }
  try {
    cases.at(argv[1])();
    std::cout << "PASS " << argv[1] << std::endl;
    return 0;
  } catch (const std::exception& e) {
    std::cerr << "FAIL " << argv[1] << ": " << e.what() << std::endl;
    return 1;
  }
}
inline void Compare(const TH1& got, const TH1& exp, bool errors = true, double tol = 1e-8) {
  CHECK(got.GetDimension() == exp.GetDimension());
  CHECK(got.GetNcells() == exp.GetNcells());
  for (int axis = 0; axis < got.GetDimension(); ++axis) {
    auto a = axis == 0 ? got.GetXaxis() : axis == 1 ? got.GetYaxis() : got.GetZaxis();
    auto b = axis == 0 ? exp.GetXaxis() : axis == 1 ? exp.GetYaxis() : exp.GetZaxis();
    CHECK(a->GetNbins() == b->GetNbins());
    for (int i = 1; i <= a->GetNbins() + 1; ++i)
      NEAR(a->GetBinLowEdge(i), b->GetBinLowEdge(i), tol);
  }
  for (int i = 0; i < got.GetNcells(); ++i) {
    if (!std::isfinite(got.GetBinContent(i)) || std::abs(got.GetBinContent(i) - exp.GetBinContent(i)) > tol
        || (errors && (!std::isfinite(got.GetBinError(i)) || std::abs(got.GetBinError(i) - exp.GetBinError(i)) > tol))) {
      std::cerr << got.GetName() << " global bin " << i << " content " << got.GetBinContent(i) << " vs " << exp.GetBinContent(i)
                << ", error " << got.GetBinError(i) << " vs " << exp.GetBinError(i) << '\n';
      throw std::runtime_error("histogram mismatch (includes flow bins)");
    }
  }
  NEAR(got.GetEntries(), exp.GetEntries(), tol);
}
