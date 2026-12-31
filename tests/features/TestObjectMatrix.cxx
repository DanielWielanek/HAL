#include "TestUtils.h"
#include <ObjectMatrix.h>
#include <TH1.h>
#include <TList.h>
#include <TNamed.h>
#include <TROOT.h>
#include <complex>
#include <functional>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <vector>

namespace {
  void TestObjectMatrix() {
    TNamed proto("proto", "original");
    Hal::ObjectMatrix_2 m;
    m.Init(2, 3, &proto);
    auto* o = dynamic_cast<TNamed*>(m.At(1, 2));
    CHECK(o != nullptr);
    o->SetTitle("changed");
    Hal::ObjectMatrix_2 copy(m), assigned;
    assigned = m;
    o->SetTitle("again");
    CHECK(std::string(copy.At(1, 2)->GetTitle()) == "changed");
    CHECK(std::string(assigned.At(1, 2)->GetTitle()) == "changed");
    m.Init(1, 2, &proto);
    std::unique_ptr<TList> flat(m.GetFlatList());
    CHECK(!flat->IsOwner());
    CHECK(flat->GetSize() == 2);
  }
}  // namespace

int main(int argc, char** argv) {
  gROOT->SetBatch(kTRUE);
  TH1::AddDirectory(kFALSE);
  const std::map<std::string, std::function<void()>> tests = {
    {"ObjectMatrix", TestObjectMatrix},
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
