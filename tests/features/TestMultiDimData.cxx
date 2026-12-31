#include "TestUtils.h"
#include <MultiDimDataManager.h>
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
  void TestMultiDimData() {
    Hal::MultiDimDataManager mgr;
    mgr.AddParameter("x", 0, 2, 1);
    mgr.AddParameter("y", 0, 3, 1);
    mgr.AddParameter("z", 0, 4, 1);
    mgr.Init();
    for (int x = 0; x < 3; ++x)
      for (int y = 0; y < 4; ++y)
        for (int z = 0; z < 5; ++z) {
          const int expected = x * 20 + y * 5 + z;
          const int bin      = mgr.GetIndexInt({x, y, z});
          CHECK(bin == expected);
          CHECK(mgr.GetIndexes(bin) == std::vector<int>({x, y, z}));
          CHECK(mgr.GetIndexAny({double(x), double(y), double(z)}) == bin);
          const auto vals = mgr.GetValues(bin);
          CHECK(vals.size() == 3);
          NEAR(vals[0], x, 1e-12);
          NEAR(vals[1], y, 1e-12);
          NEAR(vals[2], z, 1e-12);
        }
  }
}  // namespace

int main(int argc, char** argv) {
  gROOT->SetBatch(kTRUE);
  TH1::AddDirectory(kFALSE);
  const std::map<std::string, std::function<void()>> tests = {
    {"MultiDimData", TestMultiDimData},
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
