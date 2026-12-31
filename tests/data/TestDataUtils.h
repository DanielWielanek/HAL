#pragma once
#include "../HalExtraTestUtils.h"
#include "McEvent.h"
#include "McTrack.h"
#include "VirtualEvent.h"
#include <initializer_list>
#include <iostream>
#include <memory>
#include <string>
#include <utility>

// McEvent is abstract. Use HAL's registered McTrack class in a minimal event.
class TestMcEvent : public Hal::McEvent {
public:
  TestMcEvent() : McEvent("Hal::McTrack") {}
  TestMcEvent(const TestMcEvent& other) : McEvent(other) {}
  Hal::EventInterface* CreateInterface() const override { return new Hal::VirtualEventInterface(); }
  Hal::Event* GetNewEvent() const override { return new TestMcEvent(); }
};

inline Hal::McTrack* AddMc(TestMcEvent& event, int id, int pdg = 211) {
  auto* t = static_cast<Hal::McTrack*>(event.AddTrack());
  CHECK(t != nullptr);
  t->SetID(id);
  t->SetPdg(pdg);
  t->SetMomentum(0.1, 0.2, 0.3, 1.0);
  t->SetPrimary();
  return t;
}

inline void FourNear(const TLorentzVector& a, const TLorentzVector& b, double tol = 1e-10) {
  NEAR(a.X(), b.X(), tol);
  NEAR(a.Y(), b.Y(), tol);
  NEAR(a.Z(), b.Z(), tol);
  NEAR(a.T(), b.T(), tol);
}

inline int RunCase(int argc, char** argv, std::initializer_list<std::pair<const char*, void (*)()>> cases) {
  if (argc != 2) {
    std::cerr << "Provide one test case name\n";
    return 2;
  }
  for (const auto& test : cases) {
    if (std::string(argv[1]) != test.first) continue;
    try {
      test.second();
      std::cout << "PASS " << test.first << '\n';
      return 0;
    } catch (const std::exception& e) {
      std::cerr << "FAIL " << test.first << ": " << e.what() << '\n';
      return 1;
    }
  }
  std::cerr << "Unknown test case: " << argv[1] << '\n';
  return 2;
}
