#include "TestUtils.h"
#include <CompressionMap.h>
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
  void TestCompressionMap() {
    Hal::CompressionMap m;
    m.Reset(8);
    for (int i : {0, 3, 7})
      m.MarkAsGood(i);
    m.Recalculate();
    CHECK(m.GetNewSize() == 3);
    CHECK(m.GetNewIndex(2) == -1);
    CHECK(m.GetNewIndex(3) == 1);
    CHECK(m.GetOldIndex(2) == 7);
    Hal::CompressionMap copy(m), assigned;
    assigned = m;
    m.Reset(2);
    m.MarkAsGood(1);
    m.Recalculate();
    CHECK(m.GetNewIndex(0) == -1);
    CHECK(m.GetNewSize() == 1);
    CHECK(copy.GetOldIndex(2) == 7);
    CHECK(assigned.GetNewIndex(3) == 1);
    Hal::CompressionMap empty, emptyCopy(empty);
    CHECK(emptyCopy.GetNewSize() == 0);
  }
}  // namespace

int main(int argc, char** argv) {
  gROOT->SetBatch(kTRUE);
  TH1::AddDirectory(kFALSE);
  const std::map<std::string, std::function<void()>> tests = {
    {"CompressionMap", TestCompressionMap},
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
