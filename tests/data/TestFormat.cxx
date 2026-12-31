#include "DataFormatManager.h"
#include "InputDataInfo.h"
#include "TestDataUtils.h"
#include "ToFTrack.h"
#include "TpcTrack.h"

namespace {
  void Register() {
    auto* m = Hal::DataFormatManager::Instance();
    m->Reset();
    auto a = m->RegisterFormat(), b = m->RegisterFormat();
    CHECK(a == 0 && b == 1);
    auto* format = new TestMcEvent;
    m->SetFormat(format, a, Hal::EFormatDepth::kAll);
    CHECK(m->FormatExist(a, Hal::EFormatDepth::kBuffered));
    CHECK(m->FormatExist(a, Hal::EFormatDepth::kNonBuffered));
    CHECK(!m->FormatExist(b, Hal::EFormatDepth::kBuffered));
    std::unique_ptr<Hal::Event> ev(m->GetNewEvent(a));
    std::unique_ptr<Hal::Track> tr(m->GetNewTrack(a));
    CHECK(ev && ev.get() != format);
    CHECK(dynamic_cast<Hal::McTrack*>(tr.get()));
    m->Reset();
  }
  void Bounds() {
    auto* m = Hal::DataFormatManager::Instance();
    m->Reset();
    m->RegisterFormat();
    for (int i : {-2, -1, 1, 100}) {
      CHECK(m->GetFormat(i) == nullptr);
      CHECK(!m->FormatExist(i));
    }
    m->Reset();
  }
  class CountedEvent : public TestMcEvent {
    int& count;

  public:
    explicit CountedEvent(int& c) : count(c) {}
    ~CountedEvent() override { ++count; }
  };
  void SharedReset() {
    auto* m = Hal::DataFormatManager::Instance();
    m->Reset();
    int destroyed = 0;
    auto* format  = new CountedEvent(destroyed);
    m->SetFormat(format, m->RegisterFormat(), Hal::EFormatDepth::kAll);
    m->SetFormat(format, m->RegisterFormat(), Hal::EFormatDepth::kAll);
    m->Reset();
    CHECK(destroyed == 1);
    m->Reset();
    CHECK(destroyed == 1);
  }
  void Files() {
    Hal::InputDataInfo info(std::vector<std::vector<TString>> {{"a", "b"}, {"c", "d"}, {"e", "f"}});
    CHECK(info.GetNFiles() == 2 && info.GetFriendsLevel() == 2);
    CHECK(info.GetSafeFile(-1, 1) == "b" && info.GetSafeFile(0, 0) == "c" && info.GetSafeFile(1, 1) == "f");
    CHECK(info.GetSafeFile(-1, 2).IsNull());
    CHECK(info.GetSafeFile(-1, -1).IsNull());
    CHECK(info.GetSafeFile(-2, 0).IsNull());
    CHECK(info.GetSafeFiles(-2).empty());
    CHECK(info.GetSafeFiles(2).empty());
  }
}  // namespace
int main(int argc, char** argv) {
  return RunCase(
    argc,
    argv,
    {{"FormatRegister", Register}, {"FormatBounds", Bounds}, {"FormatSharedReset", SharedReset}, {"InputFiles", Files}});
}
