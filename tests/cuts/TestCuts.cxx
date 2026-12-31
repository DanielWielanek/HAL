#include "../data/TestDataUtils.h"
#include "../femto/TestCommon.h"
#include "SameMotherMcCut.h"
#include "SubCut.h"
#include "TwoTrack.h"
#include "TwoTrackDphiDetaCut.h"
#include "VirtualTrack.h"
#include <limits>
namespace {
  void Limits() {
    Hal::SubCut cut(2);
    for (int i = 0; i < 2; ++i) {
      cut.SetMin(-1., i);
      cut.SetMax(1., i);
      cut.SetValue(0., i);
    }
    for (double x : {-1., 0., 1.}) {
      cut.SetValue(x);
      CHECK(cut.Validate());
    }
    for (double x : {-1.00001, 1.00001, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()}) {
      cut.SetValue(x);
      CHECK(!cut.Validate());
      CHECK(!cut.ValidateAbs());
    }
    cut.SetMin(.2);
    cut.SetMax(.8);
    cut.SetValue(-.5);
    CHECK(cut.ValidateAbs());
    CHECK(!cut.Validate());
  }
  void Mother() {
    TestMcEvent a, b;
    auto* x = AddMc(a, 1);
    auto* y = AddMc(a, 2);
    auto* z = AddMc(b, 3);
    Hal::TwoTrack pair;
    Hal::SameMotherMcCut cut;
    x->SetMotherIndex(4);
    y->SetMotherIndex(4);
    z->SetMotherIndex(4);
    pair.FastBuild(x, y);
    CHECK(cut.Pass(&pair));
    NEAR(cut.GetValue(), 1., 0);
    pair.FastBuild(x, z);
    CHECK(!cut.Pass(&pair));
    NEAR(cut.GetValue(), 0., 0);
    y->SetMotherIndex(-1);
    pair.FastBuild(x, y);
    CHECK(!cut.Pass(&pair));
    x->SetMotherIndex(-1);
    CHECK(!cut.Pass(&pair));
  }
  void PhiEta() {
    constexpr double pi = 3.14159265358979323846;
    Hal::VirtualTrack a, b;
    TLorentzVector v, w;
    v.SetPtEtaPhiM(1., .7, pi - .01, .13957);
    w.SetPtEtaPhiM(.8, -.4, -pi + .02, .13957);
    a.SetMomentum(v.Px(), v.Py(), v.Pz(), v.E());
    b.SetMomentum(w.Px(), w.Py(), w.Pz(), w.E());
    Hal::TwoTrack pair;
    pair.FastBuild(&a, &b);
    Hal::TwoTrackDphiDetaCut cut;
    for (auto type : {Hal::TwoTrack::kSignal, Hal::TwoTrack::kRotated, Hal::TwoTrack::kHemishpere}) {
      pair.SetPairType(type);
      cut.Pass(&pair);
      double phi2 = w.Phi() + (type == Hal::TwoTrack::kSignal ? 0 : pi);
      double eta2 = type == Hal::TwoTrack::kHemishpere ? -w.Eta() : w.Eta();
      NEAR(cut.GetValue(0), std::remainder(v.Phi() - phi2, 2 * pi), 1e-12);
      NEAR(cut.GetValue(1), v.Eta() - eta2, 1e-12);
    }
  }
}  // namespace
int main(int argc, char** argv) {
  return RunTests(argc, argv, {{"SubCutLimits", Limits}, {"SameMother", Mother}, {"DeltaPhiEta", PhiEta}});
}
