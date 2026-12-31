#include "../femto/TestCommon.h"
#include "CutMonitorX.h"
#include "CutsAndMonitors.h"
#include "EventBinningCut.h"
#include "EventMultiplicityCut.h"
#include "TrackChargeCut.h"
#include "VirtualEvent.h"
#include <memory>

namespace {
  class Config : public Hal::CutsAndMonitors {
  public:
    using Hal::CutsAndMonitors::AddCutMonitorRequest;
    using Hal::CutsAndMonitors::MakeCutMonitor;
  };
  void CutCopy() {
    Hal::TrackChargeCut charge;
    charge.SetMinAndMax(1);
    Config a;
    a.AddCut(charge, "{0}");
    a.SetOptionForAllCuts("fast");
    charge.SetMinAndMax(-1);
    Config b(a);
    CHECK(a.GetNCuts() == 1 && b.GetNCuts() == 1);
    CHECK(dynamic_cast<const Hal::TrackChargeCut*>(b.GetCut(0)));
    CHECK(a.GetCut(0) != b.GetCut(0));
    NEAR(b.GetCut(0)->GetMin(), 1., 0.);
    NEAR(b.GetCut(0)->GetMax(), 1., 0.);
    CHECK(b.GetCutOption(0) == "{0}+fast");
  }
  void MonitorCopy() {
    Config a;
    Hal::TrackChargeCut charge;
    Hal::CutMonitorX monitor(charge.CutName(), 0);
    monitor.SetXaxis(3, -1.5, 1.5);
    a.AddCut(charge);
    a.AddCutMonitor(monitor, "{0}");
    a.SetOptionForAllMonitors("re");
    Config b(a);
    CHECK(a.GetNCutMonitors() == 1 && b.GetNCutMonitors() == 1);
    CHECK(dynamic_cast<const Hal::CutMonitorX*>(b.GetMonitor(0)));
    CHECK(a.GetMonitor(0) != b.GetMonitor(0));
    CHECK(b.GetCutMonitorOption(0) == "{0}+re");
  }
  void Requests() {
    Config a;
    Hal::TrackChargeCut c;
    a.AddCut(c);
    a.AddCutMonitorRequest(Hal::CutMonAxisConf(0, 0, 3, -1.5, 1.5));
    Config b(a);
    CHECK(b.GetNRequest() == 1);
    std::unique_ptr<Hal::CutMonitor> m(b.MakeCutMonitor(0));
    CHECK(dynamic_cast<Hal::CutMonitorX*>(m.get()));
    CHECK(b.MakeCutMonitor(1) == nullptr);
    b.AddCutMonitorRequest(Hal::CutMonAxisConf(42));
    CHECK(b.MakeCutMonitor(1) == nullptr);
  }
  void Binning() {
    Hal::EventTotalTrackNoCut cut;
    Hal::EventBinningCut bins(cut, {{0., 2., 5., 8.}});
    CHECK(bins.GetBinsNo() == 3);
    Hal::VirtualEvent event;
    const int expected[] = {0, 0, 0, 1, 1, 1, 2, 2, 2, -1};
    for (int n = 0; n < 10; ++n) {
      event.Clear();
      for (int i = 0; i < n; ++i)
        event.AddTrack();
      CHECK(bins.Pass(&event) == (expected[n] >= 0));
      CHECK(bins.CheckBin(&event) == expected[n]);
    }
  }
}  // namespace
int main(int argc, char** argv) {
  return RunTests(
    argc, argv, {{"CutCopy", CutCopy}, {"MonitorCopy", MonitorCopy}, {"MonitorRequests", Requests}, {"Binning", Binning}});
}
