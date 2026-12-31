#include "../data/TestDataUtils.h"
#include "AnalysisManager.h"
#include "DataManager.h"
#include "InputDataInfo.h"
#include "RootIOManager.h"
#include "Source.h"
#include "Task.h"
#include "TriggerTask.h"
#include "V0Track.h"
#include <TChain.h>
#include <TFile.h>
#include <TMemFile.h>
#include <TNamed.h>
#include <TSystem.h>
#include <TTree.h>
#include <cstdio>

namespace {
  void RoundTrip() {
    TMemFile file("hal_data_test.root", "RECREATE");
    Hal::VirtualEvent src;
    src.SetEventID(123);
    auto* t = src.AddTrack();
    t->SetID(456);
    t->SetMomentum(.1, .2, .3, 1.);
    t->EnableV0(true);
    auto* info = t->GetV0Info();
    CHECK(info);
    info->SetPdg(3122);
    info->SetId(0);
    CHECK(file.WriteObject(&src, "event") > 0);
    auto* dst = file.Get<Hal::VirtualEvent>("event");
    CHECK(dst && dst != &src && dst->GetEventID() == 123 && dst->GetTotalTrackNo() == 1);
    auto* out = dst->GetTrack(0);
    CHECK(out->GetID() == 456 && out->IsV0());
    FourNear(out->GetMomentum(), t->GetMomentum());
    // Track::fEvent is explicitly transient in ROOT.
    out->SetEvent(dst);
    CHECK(out->GetV0Info() && out->GetV0Info()->GetPdg() == 3122);
  }
  struct TempFile {
    TString path;
    explicit TempFile(const char* label) : path(Form("hal_data_%s_%d.root", label, gSystem->GetPid())) {}
    ~TempFile() { std::remove(path.Data()); }
  };
  void WriteEvents(const TString& path, int start, int n) {
    TFile file(path, "RECREATE");
    CHECK(!file.IsZombie());
    TNamed entry;
    TTree tree("events", "events");
    tree.Branch("event", &entry);
    for (int i = start; i < start + n; ++i) {
      entry.SetName(Form("%d", i));
      CHECK(tree.Fill() > 0);
    }
    CHECK(tree.Write() > 0);
  }
  void Chain() {
    TempFile a("chain_a"), b("chain_b");
    WriteEvents(a.path, 0, 3);
    WriteEvents(b.path, 3, 4);
    Hal::InputRootDataInfo info(std::vector<std::vector<TString>> {{a.path, b.path}});
    auto* chain = info.GetChain();
    CHECK(chain && chain->GetEntries() == 7);
    TNamed* obj = nullptr;
    CHECK(chain->SetBranchAddress("event", &obj) >= 0);
    for (int i = 0; i < 7; ++i) {
      CHECK(chain->GetEntry(i) > 0 && obj);
      CHECK(TString(obj->GetName()) == Form("%d", i));
    }
    chain->ResetBranchAddresses();
    delete obj;
    // GetChain's ownership is shared with RootIOManager in production. No manager here.
    delete chain;
  }
  class Select : public Hal::TriggerTask {
    TNamed* event = nullptr;

  public:
    EInitFlag Init() override {
      event = dynamic_cast<TNamed*>(Hal::DataManager::Instance()->GetObject("event"));
      return event ? EInitFlag::kSUCCESS : EInitFlag::kFATAL;
    }
    void Exec(Option_t*) override {
      if (TString(event->GetName()).Atoi() % 2 == 0)
        MarkAsGood();
      else
        MarkAsBad();
    }
  };
  class Count : public Hal::Task {
    int& calls;
    TNamed* event = nullptr;
    TNamed out;

  public:
    explicit Count(int& c) : calls(c) {}
    EInitFlag Init() override {
      event = dynamic_cast<TNamed*>(Hal::DataManager::Instance()->GetObject("event"));
      Hal::DataManager::Instance()->Register("selected", "test", &out, true);
      return event ? EInitFlag::kSUCCESS : EInitFlag::kFATAL;
    }
    void Exec(Option_t*) override {
      ++calls;
      out.SetName(event->GetName());
    }
  };
  void Pipeline(bool trigger) {
    TempFile in("ana_in"), out("ana_out");
    WriteEvents(in.path, 0, 10);
    int calls = 0;
    {
      Hal::AnalysisManager manager;
      manager.FixRoot();
      auto* source = new Hal::RootSource(in.path);
      manager.SetOutTreeName("HalTree");
      manager.SetSource(source);
      manager.SetOutput(out.path);
      if (trigger) manager.AddTask(new Select);
      manager.AddTask(new Count(calls));
      CHECK(manager.Init());
      manager.Run(2, 8);
    }
    CHECK(calls == (trigger ? 3 : 6));
    TFile file(out.path, "READ");
    CHECK(!file.IsZombie());
    auto* tree = file.Get<TTree>("HalTree");
    CHECK(tree && tree->GetEntries() == calls);
    TNamed* selected = nullptr;
    CHECK(tree->SetBranchAddress("selected", &selected) >= 0);
    for (int i = 0; i < calls; ++i) {
      CHECK(tree->GetEntry(i) > 0 && selected);
      CHECK(TString(selected->GetName()) == Form("%d", 2 + (trigger ? 2 : 1) * i));
    }
    tree->ResetBranchAddresses();
    delete selected;
  }
  void Trigger() { Pipeline(true); }
  void Range() { Pipeline(false); }
}  // namespace
int main(int argc, char** argv) {
  return RunCase(
    argc, argv, {{"RootRoundTrip", RoundTrip}, {"RootChain", Chain}, {"TriggerRejection", Trigger}, {"RunRange", Range}});
}
