#include "ComplexEvent.h"
#include "ComplexTrack.h"
#include "CompressionMap.h"
#include "DataFormat.h"
#include "EventInterfaceAdvanced.h"
#include "ExpTrack.h"
#include "McTrackInterface.h"
#include "TestDataUtils.h"
#include "V0Track.h"
#include "XiTrack.h"

namespace {
  void Fill(TestMcEvent& ev) {
    ev.SetEventID(123);
    ev.SetImpactParameter(4.5);
    ev.SetPhi(0.37, 0.02);
    ev.GetVertex()->SetXYZT(1, 2, 3, 4);
    AddMc(ev, 100, 3122);
    AddMc(ev, 200, 2212)->SetMotherIndex(0);
    auto* t = AddMc(ev, 300, -211);
    t->SetMotherIndex(0);
    t->SetFreezeoutPosition(1, 2, 3, 4);
    t->SetStartPosition(4, 3, 2, 1);
    t->SetCharge(-1);
    t->SetStatus(7);
    t->SetGlobal(true);
  }

  void CheckCopy(TestMcEvent& ev) {
    CHECK(ev.GetTotalTrackNo() == 3);
    CHECK(ev.GetEventID() == 123);
    NEAR(ev.GetImpactParameter(), 4.5, 1e-12);
    NEAR(ev.GetPhi(), 0.37, 1e-12);
    NEAR(ev.GetPhiError(), 0.02, 1e-12);
    FourNear(*ev.GetVertex(), TLorentzVector(1, 2, 3, 4));
    for (int i = 0; i < 3; ++i) {
      CHECK(ev.GetTrack(i)->GetEvent() == &ev);
      CHECK(ev.GetTrack(i)->GetThisID() == i);
      CHECK(ev.GetTrack(i)->GetID() == (i + 1) * 100);
    }
    auto* t = static_cast<Hal::McTrack*>(ev.GetTrack(2));
    CHECK(t->GetPdg() == -211);
    CHECK(t->GetMotherIndex() == 0);
    CHECK(t->IsGoodSecondary());
    CHECK(t->GetStatus() == 7 && t->GetCharge() == -1 && t->IsGlobal());
    FourNear(t->GetMomentum(), TLorentzVector(.1, .2, .3, 1));
    FourNear(t->GetFreezeoutPosition(), TLorentzVector(1, 2, 3, 4));
    FourNear(t->GetStartPosition(), TLorentzVector(4, 3, 2, 1));
  }

  void CopyCtor() {
    std::unique_ptr<TestMcEvent> copy;
    {
      TestMcEvent src;
      Fill(src);
      copy = std::make_unique<TestMcEvent>(src);
      CheckCopy(*copy);
      CHECK(copy->GetTrack(0) != src.GetTrack(0));
      copy->GetTrack(0)->SetID(999);
      CHECK(src.GetTrack(0)->GetID() == 100);
      copy->GetTrack(0)->SetID(100);
    }
    CheckCopy(*copy);
  }
  void Build() {
    TestMcEvent src, dst;
    Fill(src);
    for (int i = 0; i < 5; ++i)
      AddMc(dst, i);
    dst.Build(&src);
    CheckCopy(dst);
    dst.GetTrack(2)->SetID(777);
    CHECK(src.GetTrack(2)->GetID() == 300);
  }
  void Reuse() {
    TestMcEvent ev;
    auto* a = AddMc(ev, 1);
    a->EnableV0(true);
    a->SetPileUp(true);
    a->SetMotherIndex(4);
    ev.Clear();
    CHECK(ev.GetTotalTrackNo() == 0 && ev.GetTotalV0No() == 0);
    auto* b = ev.AddTrack();
    CHECK(b->GetEvent() == &ev && b->GetThisID() == 0);
    CHECK(!b->IsV0() && !b->IsGoodV0() && !b->IsPileUp() && !b->IsGoodSecondary());
  }
  void Flags() {
    Hal::McTrack t;
    t.SetMotherIndex(3);
    CHECK(t.IsGoodSecondary() && !t.IsPrimary());
    t.SetMotherIndex(-2);
    CHECK(!t.IsPrimary() && !t.IsGoodSecondary());
    t.SetPrimary();
    CHECK(t.IsPrimary() && t.GetMotherIndex() == -1);
    Hal::ExpTrack exp;
    exp.SetGlobal(true);
    CHECK(exp.IsGlobal());
    exp.SetGlobal(false);
    CHECK(!exp.IsGlobal());
  }
  void V0Copy() {
    TestMcEvent src, dst;
    auto* v = AddMc(src, 10, 3122);
    AddMc(src, 11, 2212);
    AddMc(src, 12, -211);
    v->EnableV0(true);
    auto* info = v->GetV0Info();
    CHECK(info != nullptr);
    info->SetId(0);
    info->SetPosId(1);
    info->SetNegId(2);
    info->SetPdg(3122);
    info->SetPdgDaughters(2212, -211);
    info->SetAlphaArm(.25);
    dst.Build(&src);
    CHECK(dst.GetTotalV0No() == 1);
    auto* t = dst.GetTrack(0);
    CHECK(t->IsV0() && t->IsGoodV0());
    auto* out = t->GetV0Info();
    CHECK(out && out != info);
    CHECK(out->GetPdg() == 3122 && out->GetPosId() == 1 && out->GetNegId() == 2);
    NEAR(out->GetAlphaArm(), .25, 1e-12);
    out->SetAlphaArm(.5);
    NEAR(info->GetAlphaArm(), .25, 1e-12);
  }
  void XiIndices() {
    Hal::XiTrack2 x;
    x.SetId(9);
    x.SetBachelorId(8);
    x.SetV0Id(7);
    CHECK(x.GetId() == 9 && x.GetBachelorId() == 8 && x.GetV0Id() == 7);
    Hal::XiTrack3 y;
    y.SetId(6);
    y.SetBachelorId(5);
    y.SetGranddau1Id(4);
    y.SetGranddau2Id(3);
    CHECK(y.GetId() == 6 && y.GetBachelorId() == 5 && y.GetGranddau1Id() == 4 && y.GetGranddau2Id() == 3);
    Hal::XiTrack2 xcopy;
    xcopy.CopyData(&x);
    CHECK(xcopy.GetId() == 9 && xcopy.GetBachelorId() == 8 && xcopy.GetV0Id() == 7);
    Hal::XiTrack3 ycopy;
    ycopy.CopyData(&y);
    CHECK(ycopy.GetId() == 6 && ycopy.GetBachelorId() == 5 && ycopy.GetGranddau1Id() == 4 && ycopy.GetGranddau2Id() == 3);
  }
  void Compress(bool inplace) {
    TestMcEvent src, dst;
    AddMc(src, 10);
    auto* v = AddMc(src, 11, 3122);
    AddMc(src, 12);
    AddMc(src, 13, 2212)->SetMotherIndex(1);
    AddMc(src, 14, -211)->SetMotherIndex(1);
    AddMc(src, 15)->SetMotherIndex(2);  // mother removed
    v->EnableV0(true);
    auto* info = v->GetV0Info();
    CHECK(info);
    info->SetId(1);
    info->SetPosId(3);
    info->SetNegId(4);
    Hal::CompressionMap map;
    map.Reset(6);
    for (int i : {1, 3, 4, 5})
      map.MarkAsGood(i);
    map.Recalculate();
    if (inplace)
      src.Compress(map);
    else
      dst.Build(&src, map);
    auto& ev = inplace ? src : dst;
    CHECK(ev.GetTotalTrackNo() == 4);
    int ids[] = {11, 13, 14, 15};
    for (int i = 0; i < 4; ++i) {
      CHECK(ev.GetTrack(i)->GetID() == ids[i]);
      CHECK(ev.GetTrack(i)->GetThisID() == i && ev.GetTrack(i)->GetEvent() == &ev);
    }
    CHECK(ev.GetTrack(1)->GetMotherIndex() == 0 && ev.GetTrack(2)->GetMotherIndex() == 0);
    CHECK(!ev.GetTrack(3)->IsPrimary() && !ev.GetTrack(3)->IsGoodSecondary());
    auto* cv = ev.GetTrack(0)->GetV0Info();
    CHECK(cv);
    CHECK(cv->GetPosId() == 1 && cv->GetNegId() == 2);
  }
  void CopyCompress() { Compress(false); }
  void InplaceCompress() { Compress(true); }
  void Transform() {
    Hal::McTrack t;
    t.SetMomentum(.3, .4, .5, 1.5);
    auto initial = t.GetMomentum();
    t.RotateZ(0.7);
    t.RotateZ(-0.7);
    FourNear(t.GetMomentum(), initial);
    t.Boost(.1, .2, -.1);
    NEAR(t.GetMomentum().M2(), initial.M2(), 1e-10);
    t.Boost(-.1, -.2, .1);
    FourNear(t.GetMomentum(), initial);
  }
  class Row : public Hal::McTrackInterface {
  public:
    int i = 0;
    Int_t GetID() const override { return 100 + i; }
    Double_t GetPx() const override { return 1 + i; }
    Double_t GetPy() const override { return 3 + i; }
    Double_t GetPz() const override { return 5 + i; }
    Double_t GetE() const override { return 20 + i; }
    Int_t GetPdg() const override { return i ? 2212 : 211; }
    Double_t GetFreezX() const override { return 10 + i; }
    Double_t GetStartT() const override { return 30 + i; }
    Int_t GetMotherIndex() const override { return -1; }
  };
  class Input : public Hal::EventInterfaceAdvanced {
  public:
    Input() : EventInterfaceAdvanced(new Row) {}
    void Compress(Int_t*, Int_t) override {}
    void CopyData(Hal::EventInterface*) override {}
    void CopyAndCompress(Hal::EventInterface*, Int_t*, Int_t) override {}
    void FillTrackInterface(Hal::TrackInterface* t, Int_t i) override { static_cast<Row*>(t)->i = i; }
    Int_t GetTotalTrackNo() const override { return 2; }
    TObject* GetRawTrackPointer(Int_t) const override { return nullptr; }
    TObject* GetRawEventPointer() const override { return nullptr; }
  };
  void Update() {
    TestMcEvent ev;
    Input source;
    ev.Update(&source);
    CHECK(ev.GetTotalTrackNo() == 2);
    for (int i = 0; i < 2; ++i) {
      auto* t = static_cast<Hal::McTrack*>(ev.GetTrack(i));
      CHECK(t->GetID() == 100 + i);
      FourNear(t->GetMomentum(), TLorentzVector(1 + i, 3 + i, 5 + i, 20 + i));
      CHECK(t->GetPdg() == (i ? 2212 : 211));
      NEAR(t->GetFreezeoutPosition().X(), 10 + i, 1e-12);
      NEAR(t->GetStartPosition().T(), 30 + i, 1e-12);
    }
  }
  void VirtualCopy() {
    Hal::VirtualEvent src;
    auto* t = src.AddTrack();
    t->SetID(123);
    Hal::VirtualEvent dst(src);
    CHECK(dst.GetTotalTrackNo() == 1);
    CHECK(dst.GetTrack(0)->GetID() == 123 && dst.GetTrack(0)->GetEvent() == &dst);
    CHECK(dst.GetTrack(0) != t);
  }
  void ComplexCopy() {
    auto* re = new TestMcEvent;
    auto* im = new TestMcEvent;
    Hal::ComplexEvent src(re, im);
    AddMc(*re, 101);
    AddMc(*im, 202);
    auto* t = static_cast<Hal::ComplexTrack*>(src.AddTrack());
    t->SetMatchID(0);
    t->SetRealTrack(re->GetTrack(0));
    t->SetImgTrack(im->GetTrack(0));
    t->SetMomentum(.1, .2, .3, 1);
    Hal::ComplexEvent dst(src);
    CHECK(dst.GetRealEvent() != re && dst.GetImgEvent() != im);
    auto* c = static_cast<Hal::ComplexTrack*>(dst.GetTrack(0));
    CHECK(c->GetEvent() == &dst);
    CHECK(c->GetRealTrack() == dst.GetRealEvent()->GetTrack(0));
    CHECK(c->GetImgTrack() == dst.GetImgEvent()->GetTrack(0));
    CHECK(c->GetRealTrack()->GetID() == 101 && c->GetImgTrack()->GetID() == 202);
  }
}  // namespace
int main(int argc, char** argv) {
  return RunCase(argc,
                 argv,
                 {{"EventCopy", CopyCtor},
                  {"EventBuild", Build},
                  {"EventReuse", Reuse},
                  {"TrackFlags", Flags},
                  {"V0Copy", V0Copy},
                  {"XiIndices", XiIndices},
                  {"EventCopyCompress", CopyCompress},
                  {"EventCompress", InplaceCompress},
                  {"TrackTransform", Transform},
                  {"EventUpdate", Update},
                  {"VirtualEventCopy", VirtualCopy},
                  {"ComplexEventCopy", ComplexCopy}});
}
