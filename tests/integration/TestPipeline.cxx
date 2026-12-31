#include "../femto/Reference.h"
#include "../femto/TestCommon.h"
#include "AnalysisManager.h"
#include "Const.h"
#include "DataManager.h"
#include "Event.h"
#include "Femto1DCF.h"
#include "Femto3DCF.h"
#include "FemtoBasicAna.h"
#include "FemtoCorrFuncSimple.h"
#include "ObjectMatrix.h"
#include "Source.h"
#include "Task.h"
#include "TrackChargeCut.h"
#include "VirtualEvent.h"
#include "VirtualTrack.h"
#include <TDatabasePDG.h>
#include <TFile.h>
#include <TH3D.h>
#include <TNamed.h>
#include <TParticlePDG.h>
#include <TTree.h>
#include <array>
#include <random>
#include <vector>
namespace {
  constexpr int NEvents = 14, MixSize = 4;
  struct Particle {
    TLorentzVector p;
    int charge;
  };
  using Events = std::vector<std::vector<Particle>>;
  double Mass(int pid) {
    auto* p = TDatabasePDG::Instance()->GetParticle(pid);
    CHECK(p);
    return p->Mass();
  }
  Events Generate(double ma, double mb) {
    std::mt19937 rng(140103);
    std::uniform_real_distribution<double> u(-.64, .64);
    Events events(NEvents);
    for (int e = 0; e < NEvents; ++e)
      for (int charge : {1, -1}) {
        int n = charge == 1 ? 3 + e % 4 : 2 + (e + 1) % 3;
        for (int i = 0; i < n; ++i) {
          double x = u(rng), y = u(rng), z = u(rng);
          events[e].push_back({ref::P(x, y, z, charge == 1 ? ma : mb), charge});
        }
      }
    return events;
  }
  // No ROOT dictionary for test class necessary: never stream this event, only register in memory.
  class ToyEvent : public Hal::Event {
  public:
    ToyEvent() : Event("Hal::VirtualTrack") {}
    Hal::Event* GetNewEvent() const override { return new ToyEvent(); }
    Hal::EventInterface* CreateInterface() const override { return new Hal::VirtualEventInterface(); }
  };
  class Generator : public Hal::Task {
    const Events& data;
    ToyEvent event;
    int i = 0;

  public:
    explicit Generator(const Events& e) : data(e) {}
    EInitFlag Init() override {
      CHECK(Hal::DataManager::Instance()->GetObject("event"));  // activate the input branch
      Hal::DataManager::Instance()->Register(Hal::Const::DefaultBranchName(), "HalEvents", &event, kFALSE);
      return EInitFlag::kSUCCESS;
    }
    void Exec(Option_t*) override {
      CHECK(i < (int) data.size());
      event.Clear();
      event.SetEventID(i);
      for (const auto& p : data[i]) {
        auto* t = event.AddTrack();
        t->SetCharge(p.charge);
        t->SetMomentum(p.p.Px(), p.p.Py(), p.p.Pz(), p.p.E());
      }
      ++i;
    }
  };
  class Analysis : public Hal::FemtoBasicAna {
  public:
    // Test physics in memory, not report serialization/ownership.
    void FinishTask() override {}
    Hal::DividedHisto1D* Result() {
      CHECK(fCFs);
      auto* cf = dynamic_cast<Hal::FemtoCorrFunc*>(fCFs->At(0, 0));
      CHECK(cf);
      return cf->GetCF(0);
    }
  };
  // input just drives the normal AnalysisManager/ROOT I/O loop.
  void MakeInput() {
    TFile f("toy_input.root", "RECREATE");
    CHECK(!f.IsZombie());
    TTree t("events", "events");
    TNamed marker("event", "event");
    t.Branch("event", &marker);
    for (int i = 0; i < NEvents; ++i) {
      marker.SetName(Form("%d", i));
      CHECK(t.Fill() > 0);
    }
    CHECK(t.Write() > 0);
  }
  struct Hists {
    std::unique_ptr<TH1> n, d;
    explicit Hists(const Hal::DividedHisto1D& cf) {
      n.reset(static_cast<TH1*>(cf.GetNum()->Clone("reference_num")));
      d.reset(static_cast<TH1*>(cf.GetDen()->Clone("reference_den")));
      n->Reset();
      d->Reset();
      n->Sumw2();
      d->Sumw2();
    }
  };
  void Fill(TH1& h, const Particle& a, const Particle& b, ref::Frame frame, ref::Bg bg, bool abs, bool dim3) {
    auto q = ref::Momentum(a.p, b.p, frame, bg);
    auto f = [&](double v) { return abs ? std::abs(v) : v; };
    if (dim3)
      static_cast<TH3&>(h).Fill(f(q.out), f(q.side), f(q.lon));
    else
      h.Fill(f(q.scalar));
  }
  void Reference(Hists& h, const Events& events, bool id, ref::Bg bg, bool dim3, ref::Frame frame) {
    using List = std::vector<Particle>;
    std::vector<List> a, b;
    for (const auto& ev : events) {
      a.emplace_back();
      b.emplace_back();
      for (auto p : ev)
        (p.charge > 0 ? a.back() : b.back()).push_back(p);
    }
    auto same = [&](TH1& hist, const List& list, ref::Bg t) {
      for (size_t i = 0; i < list.size(); ++i)
        for (size_t j = i + 1; j < list.size(); ++j)
          Fill(hist, list[i], list[j], frame, t, id, dim3);
    };
    auto cross = [&](TH1& hist, const List& x, const List& y, ref::Bg t) {
      for (auto& p : x)
        for (auto& q : y)
          Fill(hist, p, q, frame, t, id, dim3);
    };
    for (int e = 0; e < (int) events.size(); ++e) {
      if (id)
        same(*h.n, a[e], ref::Bg::Perfect);
      else
        cross(*h.n, a[e], b[e], ref::Bg::Perfect);
      if (bg == ref::Bg::Mixed) {
        // HAL buffer contains current event + MixSize-1 previous events; starts when full.
        if (e < MixSize - 1) continue;
        for (int j = e - MixSize + 1; j < e; ++j) {
          if (id)
            cross(*h.d, a[e], a[j], bg);
          else {
            cross(*h.d, a[e], b[j], bg);
            cross(*h.d, a[j], b[e], bg);
          }
        }
      } else if (bg == ref::Bg::Charged) {
        if (id) cross(*h.d, a[e], b[e], bg);
        // charge background for non-id can swap same-sign tracks, handled with abs below.
        else {
          same(*h.d, a[e], bg);
          same(*h.d, b[e], bg);
        }
      } else if (id)
        same(*h.d, a[e], bg);
      else
        cross(*h.d, a[e], b[e], bg);
    }
  }
  void Pipeline(bool id, ref::Bg bg, bool dim3) {
    // For charge backgrounds use equal masses; non-id otherwise pi+ K-.
    // Non-id charged test uses absolute momentum, since HAL alternates AA/BB order.
    bool fold         = id || bg == ref::Bg::Charged;
    int pid2          = id ? 211 : bg == ref::Bg::Charged ? -211 : -321;
    const Events data = Generate(Mass(211), Mass(pid2));
    auto frame        = dim3 ? ref::Frame::LCMS : ref::Frame::PRF;
    auto halframe     = dim3 ? Hal::Femto::EKinematics::kLCMS : Hal::Femto::EKinematics::kPRF;
    std::unique_ptr<Hal::DividedHisto1D> model;
    if (dim3)
      model = std::make_unique<Hal::Femto3DCF>("toy", 16, fold ? 0. : -2., 2., halframe);
    else
      model = std::make_unique<Hal::Femto1DCF>("toy", 48, fold ? 0. : -2., 2., halframe);
    model->GetNum()->Sumw2();
    model->GetDen()->Sumw2();
    Hists expected(*model);
    // For charge: use folded scalar/coordinates irrespective of particle ordering.
    // Reference computes actual pairing separately, using id only for combinatorics.
    if (bg == ref::Bg::Charged && !id) {
      for (const auto& ev : data) {
        std::vector<Particle> a, b;
        for (auto p : ev)
          (p.charge == 1 ? a : b).push_back(p);
        for (auto p : a)
          for (auto q : b)
            Fill(*expected.n, p, q, frame, ref::Bg::Perfect, true, dim3);
        for (auto* list : {&a, &b})
          for (size_t i = 0; i < list->size(); ++i)
            for (size_t j = i + 1; j < list->size(); ++j)
              Fill(*expected.d, (*list)[i], (*list)[j], frame, bg, true, dim3);
      }
    } else
      Reference(expected, data, id, bg, dim3, frame);
    MakeInput();
    Hal::AnalysisManager manager;
    manager.FixRoot();
    manager.SetSource(new Hal::RootSource("toy_input.root"));
    manager.SetOutput("toy_output.root");
    manager.AddTask(new Generator(data));
    auto* ana = new Analysis;
    ana->SetPdg(211, pid2);
    ana->SetMixSize(MixSize);
    if (!id) ana->EnableNonIdentical();
    if (fold) ana->IgnoreSign();
    switch (bg) {
      case ref::Bg::Perfect: ana->SetOption("background:perfect"); break;
      case ref::Bg::Mixed: ana->SetOption("background:mixing"); break;
      case ref::Bg::Rotated: ana->SetOption("background:rotation"); break;
      case ref::Bg::Hemisphere: ana->SetOption("background:hemisphere"); break;
      case ref::Bg::Charged: ana->SetOption("background:charge"); break;
    }
    Hal::TrackChargeCut pos, neg;
    pos.SetMinAndMax(1);
    neg.SetMinAndMax(-1);
    ana->AddCut(pos, "{0}");
    if (!id || bg == ref::Bg::Charged) ana->AddCut(neg, "{1}");
    Hal::FemtoCorrFuncSimple corr(*model);
    ana->SetCorrFctn(corr);
    manager.AddTask(ana);
    CHECK(manager.Init());
    manager.Run(0, NEvents);
    auto* cf = ana->Result();
    CHECK(cf);
    auto* n = cf->GetNum();
    auto* d = cf->GetDen();
    CHECK(n && d);
    std::cout << "pairs N: " << n->GetEntries() << " expected " << expected.n->GetEntries() << "; D: " << d->GetEntries()
              << " expected " << expected.d->GetEntries() << '\n';
    std::unique_ptr<TH1> gotRatio(cf->GetHist(false));
    CHECK(gotRatio);
    std::unique_ptr<TH1> expRatio(static_cast<TH1*>(expected.n->Clone("reference_cf")));
    expRatio->Divide(expected.d.get());
    // Artifacts survive a failed histogram comparison.
    {
      TFile file("comparison.root", "RECREATE");
      CHECK(!file.IsZombie());
      n->Write("hal_num");
      d->Write("hal_den");
      gotRatio->Write("hal_cf");
      expected.n->Write();
      expected.d->Write();
      expRatio->Write();
    }
    Compare(*n, *expected.n);
    Compare(*d, *expected.d);
    Compare(*gotRatio, *expRatio);
  }
}  // namespace
int main(int argc, char** argv) {
  std::map<std::string, std::function<void()>> cases;
  for (bool id : {false, true})
    for (bool dim3 : {false, true}) {
      for (auto bg : {ref::Bg::Perfect, ref::Bg::Mixed, ref::Bg::Rotated, ref::Bg::Hemisphere, ref::Bg::Charged}) {
        auto name = std::string(id ? "ID_" : "NID_") + (dim3 ? "LCMS3D_" : "PRF1D_")
                    + (bg == ref::Bg::Perfect      ? "Perfect"
                       : bg == ref::Bg::Mixed      ? "Mixed"
                       : bg == ref::Bg::Rotated    ? "Rotated"
                       : bg == ref::Bg::Hemisphere ? "Hemisphere"
                                                   : "Charged");
        cases[name] = [=] { Pipeline(id, bg, dim3); };
      }
    }
  return RunTests(argc, argv, cases);
}
