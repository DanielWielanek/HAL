/*
 * CutCollection.cxx
 *
 *  Created on: 06-08-2013
 *      Author: Daniel Wielanek
 *      E-mail: daniel.wielanek@gmail.com
 *      Warsaw University of Technology, Faculty of Physics
 */

#include "CutCollection.h"

#include "Cout.h"
#include "CutMonitor.h"
#include "CutMonitorX.h"
#include "CutMonitorXY.h"
#include "CutMonitorXYZ.h"
#include "Event.h"
#include "EventCut.h"
#include "Package.h"
#include "Parameter.h"
#include "StdString.h"
#include "Track.h"
#include "TrackCut.h"
#include "TwoTrack.h"
#include "TwoTrackCut.h"

#include <TClass.h>
#include <TCollection.h>
#include <TList.h>
#include <algorithm>
#include <memory>


// template CutCollection<UEvent,UParticle>//
namespace Hal {
  CutCollection::CutCollection(TObjArray** container, Int_t cont_size, ECutUpdate mode, Int_t collectionNo) :
    fContainerSize(cont_size),
    fCutContainerArr(container)  // this is needed to link cut monitors in case of cloning
  {
    fMode         = mode;
    fCollectionID = collectionNo;
  }

  void CutCollection::AddCut(const Cut& cut, Hal::CutOptions opts) {
    if (fDummy) return;
    Bool_t fast       = opts.IsFast();
    Bool_t keepDouble = opts.IsKeepDouble();
    std::unique_ptr<Cut> guard(cut.MakeCopy());
    if (!guard) return;
    auto compare = [](Cut* localcut, std::vector<Cut*>& array) {
      for (int i = 0; i < array.size(); i++) {
        if (localcut->CutName() == array[i]->CutName()) return kTRUE;
      }
      return kFALSE;
    };
    Bool_t sameCut     = compare(guard.get(), fCuts);
    Bool_t sameFastCut = compare(guard.get(), fFastCuts);

    if (!fast) {  // add normal cut
      if (sameCut) {
        Cout::PrintInfo(Form("CutCollection: Cut used %s in collection no %i, cut will be removed",
                             guard->CutName().Data(),
                             guard->GetCollectionID()),
                        EInfo::kLowWarning);
        return;
      }
      if (sameFastCut) {
        if (!keepDouble) {
          Cout::PrintInfo(Form("CutCollection: Cut used %s in collection no %i in fast cuts group,  cut will "
                               "be "
                               "removed",
                               guard->ClassName(),
                               guard->GetCollectionID()),
                          EInfo::kLowWarning);
          return;
        }
      }
      guard->SetCollectionID(fCollectionID);
      fCuts.push_back(guard.release());
    } else {
      if (sameFastCut) {
        Cout::PrintInfo(Form("CutCollection: Cut used %s in collection no %i in as fast, cut will be "
                             "removed",
                             guard->CutName().Data(),
                             guard->GetCollectionID()),
                        EInfo::kLowWarning);
        return;
      }
      if (!keepDouble) {
        if (sameCut) {
          Cout::PrintInfo(Form("CutCollection: Cut used %s in collection no %i but cut will be removed",
                               guard->CutName().Data(),
                               guard->GetCollectionID()),
                          EInfo::kLowWarning);
          return;
        }
      }
      guard->SetCollectionID(fCollectionID);
      fFastCuts.push_back(guard.release());
    }
  }

  Bool_t CutCollection::CheckIfComptatiblie(Cut* cut1, Cut* cut2) {
    if (cut1 == NULL || cut2 == NULL) return kFALSE;
    if (cut1->GetUpdateRatio() != cut2->GetUpdateRatio()) return kFALSE;
    if (cut1->GetCollectionID() != cut2->GetCollectionID()) return kFALSE;
    return kTRUE;
  }

  void CutCollection::AddCutMonitor(CutMonitor* monitor) {
    if (fDummy) return;
    if (monitor == NULL) {
      Cout::PrintInfo("CutCollection: Empty monitor", EInfo::kError);
      return;
    }

    for (unsigned int i = 0; i < fCutMonitors.size(); i++) {
      if (monitor == fCutMonitors[i]) {
        Cout::PrintInfo("CutCollection: Monitor cut used", EInfo::kLowWarning);
        return;
      }
    }
    fCutMonitors.push_back(monitor);
  }

  void CutCollection::Update(Bool_t val, TObject* obj) {
    if (val) {
      ++fPassedSlow;
    } else {
      ++fFailedSlow;
    }
    for (int i = 0; i < fCutMonitorsNo; i++)
      fCutMonitors[i]->Update(val, obj);
  }

  void CutCollection::Init(Int_t task_id) {
    if (fDummy) {
      fInit = kTRUE;
      fNext.SafeInit();
      fPrev.SafeInit();
      return;
    }
    auto printInfoFailed = [](TString info, Bool_t status) {
      if (Hal::Cout::GetVerboseMode() <= EInfo::kDebugInfo) {
        Color_t col  = kGreen;
        TString flag = "GOOD";
        if (!status) {
          col  = kRed;
          flag = "BAD ";
        }
        Hal::Cout::FailSucced(info, flag, col);
      } else {
        if (!status) { Hal::Cout::PrintInfo(Form("Failed to init %s cut", info.Data()), EInfo::kLowWarning); }
      }
    };
    std::vector<TString> LogsClass, LogsReason, LogsFlags;

    if (fInit) {
      Cout::PrintInfo("CutCollection: CutCollection has been initialized", EInfo::kError);
    } else {
      Cout::PrintInfo(Form("CutCollection: cut initialization"), EInfo::kDebugInfo);
      for (unsigned int i = 0; i < fCuts.size(); i++) {
        Bool_t ok       = fCuts[i]->Init(task_id);
        TString cutName = fCuts[i]->CutName();
        if (!ok) {
          delete fCuts[i];
          fCuts.erase(fCuts.begin() + i);
          i--;
        }
        printInfoFailed(cutName, ok);
      }
      Cout::PrintInfo(Form("CutCollection: fast cut initialization"), EInfo::kDebugInfo);
      for (unsigned int i = 0; i < fFastCuts.size(); i++) {
        Bool_t ok       = fFastCuts[i]->Init(task_id);
        TString cutName = fFastCuts[i]->CutName();
        if (!ok) {
          delete fFastCuts[i];
          fFastCuts.erase(fFastCuts.begin() + i);
          i--;
        }
        printInfoFailed(cutName, ok);
      }
      Cout::PrintInfo("CutCollection: Initializing cut monitors", EInfo::kDebugInfo);
      AdvancedMonitorInitialization(task_id);
      fInit = kTRUE;
      if (fNext.GetSize() == 0) {
        fNext.SafeInit();
      } else {
        fNext.MakeUsed();
      }
      if (fPrev.GetSize() == 0) {
        fPrev.SafeInit();
      } else {
        fPrev.MakeUsed();
      }
    }
    fFastCutsNo    = (int) fFastCuts.size();
    fSlowCutsNo    = (int) fCuts.size();
    fCutMonitorsNo = (int) fCutMonitors.size();
  }

  Int_t CutCollection::MatchCut(Cut* adreess, CutCollection* input) {
    for (int i = 0; i < input->GetCutNo(); i++) {
      if (adreess == input->GetCut(i)) return i;
    }
    return -1;
  }

  CutMonitor* CutCollection::GetCutMonitor(Int_t index) const { return fCutMonitors[index]; }

  void CutCollection::AddPreviousAddr(Int_t value, Bool_t backround) {
    if (fDummy) return;
    if (backround) {
      fPrevBckg.AddAddr(value);
    } else {
      fPrev.AddAddr(value);
    }
  }

  void CutCollection::AddNextAddr(Int_t value, Bool_t backround) {
    if (fDummy) return;
    if (backround) {
      fNextBckg.AddAddr(value);
    } else {
      fNext.AddAddr(value);
    }
  }

  Cut* CutCollection::FindCut(TString name) const {
#ifdef HAL_DEBUG
    Cout::PrintInfo(Form("CutCollection: Looking for %s in subcontainer %i", name.Data(), GetCollectionID()), EInfo::kDebugInfo);
#endif
    for (auto& cut : fCuts) {
      TString name2 = cut->CutName();
      if (name2 == name) return cut;
    }
    return NULL;
  }

  CutCollection* CutCollection::Replicate(Int_t new_collection) const {
    if (fInit == kTRUE) {
      Cout::PrintInfo("CutCollection: Cant replicate initialized CutCollection - this lead "
                      "to mess with cut monitors !",
                      EInfo::kLowWarning);
    }
    CutCollection* clone = new CutCollection(fCutContainerArr, fContainerSize, fMode, new_collection);
    clone->fStep         = this->fStep;
    Hal::CutOptions opts("double");
    for (auto oriCut : fCuts)
      clone->AddCut(*oriCut, opts);

    Hal::CutOptions optsFast("fast+double");
    for (auto oriCut : fFastCuts)
      clone->AddCut(*oriCut, optsFast);

    for (auto mon : fCutMonitors) {
      std::unique_ptr<Hal::CutMonitor> moni(mon->MakeCopy());
      clone->AddCutMonitor(moni.release());
    }
    clone->fCutMonitorsNo = fCutMonitorsNo;
    clone->fFastCutsNo    = fFastCutsNo;
    clone->fSlowCutsNo    = fSlowCutsNo;
    return clone;
  }

  void CutCollection::AdvancedMonitorInitialization(Int_t task_id) {
    // linking cuts by names with pointers with cuts
    Int_t oryginal_monitors_no = (int) fCutMonitors.size();
    Int_t prev_size            = 0;
    auto printInfoFailed       = [](TString info, Bool_t status) {
      if (Hal::Cout::GetVerboseMode() <= EInfo::kDebugInfo) {
        Color_t col  = kGreen;
        TString flag = "GOOD";
        if (!status) {
          col  = kRed;
          flag = "BAD ";
        }
        Hal::Cout::FailSucced(info, flag, col);
      } else {
        if (!status) { Hal::Cout::PrintInfo(Form("Failed to init %s cutmonitor", info.Data()), EInfo::kLowWarning); }
      }
    };
    if (fPrev.IsUsed()) prev_size = fPrev.GetSize();
    std::vector<CutMonitor*> newMonitors;
    for (int i = 0; i < oryginal_monitors_no; i++) {
      CutMonitor* cutmon = fCutMonitors[i];
      TString monName    = cutmon->ClassName();
      if (cutmon->ObjMonitor()) {
        cutmon->SetCollectionID(fCollectionID);
        Bool_t init = cutmon->Init(task_id);
        if (init == kFALSE) {
          Cout::PrintInfo(Form("CutCollection: Problem with initalization obj monitor [%s]", monName.Data()), EInfo::kLowWarning);
        } else {
          Cout::PrintInfo(Form("CutCollection: Intialized obj monitor [%s]", monName.Data()), EInfo::kDebugInfo);
          newMonitors.push_back(cutmon);
          fCutMonitors[i] = nullptr;
        }
        continue;
      }
      TString sizeIssue = Form("CutCollection: Removed monitor [%s] (size issue)", monName.Data());
      if (monName == "Hal::CutMonitorX") {
        auto cuts = BasicCheckMonitor(cutmon);
        if (cuts.size() != 1) {
          Cout::PrintInfo(sizeIssue, EInfo::kDebugInfo);
        } else {
          cutmon->AddForcedCut(cuts[0], 0);
          newMonitors.push_back(cutmon);
          fCutMonitors[i] = nullptr;
        }
      } else if (monName == "Hal::CutMonitorXY") {
        auto cuts = BasicCheckMonitor(cutmon);
        if (cuts.size() != 2 || prev_size > 1) {
          Cout::PrintInfo(sizeIssue, EInfo::kDebugInfo);
        } else {
          cutmon->AddForcedCut(cuts[0], 0);
          cutmon->AddForcedCut(cuts[1], 1);
          newMonitors.push_back(cutmon);
          fCutMonitors[i] = nullptr;
        }
      } else if (monName == "Hal::CutMonitorXYZ") {
        auto cuts = BasicCheckMonitor(cutmon);
        if (cuts.size() != 3 || prev_size > 1) {
        } else {
          cutmon->AddForcedCut(cuts[0], 0);
          cutmon->AddForcedCut(cuts[1], 1);
          cutmon->AddForcedCut(cuts[2], 2);
          newMonitors.push_back(cutmon);
          fCutMonitors[i] = nullptr;
        }
      } else {
        Cout::PrintInfo(Form("CutCollection: Problems with class name %s of cuts this is an critial error", monName.Data()),
                        EInfo::kCriticalError);
      }
    }
    for (auto i : fCutMonitors) {
      delete i;
    }
    fCutMonitors = newMonitors;
    newMonitors.clear();

    std::vector<int> toRemove;
    for (unsigned int i = 0; i < fCutMonitors.size(); i++) {
      auto a = (CutMonitor*) fCutMonitors[i];
      if (!a) continue;
      for (unsigned int j = i + 1; j < fCutMonitors.size(); j++) {
        auto b = (CutMonitor*) fCutMonitors[j];
        if (!b) continue;
        if (a->AreSimilar(*b)) {
          Cout::PrintInfo(Form("CutCollection: Removed duplicates [%s] [%s]", a->ClassName(), b->ClassName()), EInfo::kDebugInfo);
          delete fCutMonitors[j];
          fCutMonitors[j] = nullptr;
        }
      }
    }

    /** TODO fix for field monitors
        for (int i = 0; i < fCutMonitors->GetEntries(); i++) {
          auto mon1 = (CutMonitor*) fCutMonitors->UncheckedAt(i);
          for (int j = i + 1; j < fCutMonitors->GetEntries(); j++) {
            auto mon2 = (CutMonitor*) fCutMonitors->UncheckedAt(j);
            if (mon1->GetAxisNo() == mon2->GetAxisNo()) {
              bool bad = sameMon(mon1, mon2);
              if (bad) {
                TString info = Form("CutCollection::AdvancedMonitorInitialization Duplicate cut found, it will be removed
       (col=%i)", GetCollectionID());

                Cout::PrintInfo(info, EInfo::kWarning);
                fCutMonitors->RemoveAt(j--);
              }
            }
          }
        }**/
    fCutMonitors.erase(std::remove(fCutMonitors.begin(), fCutMonitors.end(), nullptr), fCutMonitors.end());
    // standard initialization
    for (auto mon : fCutMonitors) {
      mon->SetCollectionID(this->fCollectionID);
      if (!mon->ObjMonitor()) {
        auto stat = mon->Init(task_id);
        printInfoFailed(mon->ClassName(), stat);
      } else {
        printInfoFailed(mon->ClassName(), true);
      }
    }
  }

  std::vector<Cut*> CutCollection::BasicCheckMonitor(CutMonitor* mon) {
    std::vector<Cut*> res;
    TString monitors[]  = {"CutMonitorX", "CutMonitorXY", "CutMonitorXYZ"};
    TString monitorName = "";
    Int_t size          = mon->GetAxisNo();
    for (int i = 0; i < size; i++) {
      monitorName = monitorName + Form("[%s] ", mon->GetCutName(i).Data());
    }
    for (int i = 0; i < size; i++) {
      auto cut = FindCut(mon->GetCutName(i));
      if (cut == nullptr) {
        Cout::PrintInfo(Form("CutCollection: %s cannot find cut %s", monitorName.Data(), mon->GetCutName(i).Data()),
                        EInfo::kLowWarning);
        return res;
      }
      if (cut->GetCutSize() <= mon->GetCutParameter(i)) {
        Cout::PrintInfo(Form("CutCollection: %s too large parameter for axis=%i [requested par no = %i]",
                             monitorName.Data(),
                             i,
                             mon->GetCutParameter(i)),
                        EInfo::kLowWarning);
        return res;
      }
      res.push_back(cut);
    }
    return res;
  }

  Int_t CutCollection::Compare(const TObject* obj) const {
    if (obj->ClassName() != this->ClassName()) return 0;
    Int_t trigg = ((CutCollection*) obj)->GetCollectionID();
    if (trigg == fCollectionID) return 0;
    if (trigg > fCollectionID) return -1;
    return 1;
  }

  void CutCollection::PrintInfo() const {
    Cout::InStars(Form(" Subcontainer trig %i", fCollectionID));
    TString mode;
    switch (fMode) {
      case (ECutUpdate::kEvent): {
        mode = "Event Upd";
      } break;
      case (ECutUpdate::kTrack): {
        mode = "Track upd";
      } break;
      case (ECutUpdate::kTwoTrack): {
        mode = "TTrack mod";
      } break;
      case (ECutUpdate::kTwoTrackBackground): {
        mode = "TTRack mixed";
      } break;
      default: Cout::PrintInfo("CutCollection: Unknown update mode inf CutCollection", EInfo::kLowWarning); break;
    }
    Cout::Text(Form("Mode %s", mode.Data()), "L", kYellow);
    for (auto cut : fCuts) {
      Cout::Text(cut->ClassName(), "L");
    }

    Cout::Text("Fast cuts", "L", kYellow);
    for (auto fastCut : fFastCuts) {
      Cout::Text(fastCut->ClassName(), "L");
    }

    for (auto mon : fCutMonitors) {
      Cout::Text(mon->ClassName(), "L");
      Cout::Database({mon->GetCutName(0)});
    }
  }

  Bool_t CutCollection::PassEvent(Event* obj) {
    Bool_t result = kTRUE;
    for (int i = 0; i < fFastCutsNo; i++) {
      if (kFALSE == ((EventCut*) fFastCuts[i])->Pass(obj)) {
        ++fFailedFast;
        return kFALSE;
      }
    }
    ++fPassedFast;
    for (int i = 0; i < fSlowCutsNo; i++) {
      if (kFALSE == ((EventCut*) fCuts[i])->Pass(obj)) { result = kFALSE; }
    }
    Update(result, obj);
    return result;
  }

  Bool_t CutCollection::PassTrack(Track* obj) {
    Bool_t result = kTRUE;
    for (int i = 0; i < fFastCutsNo; i++) {
      if (kFALSE == ((TrackCut*) fFastCuts[i])->Pass(obj)) {
        ++fFailedFast;
        return kFALSE;
      }
    }
    ++fPassedFast;
    for (int i = 0; i < fSlowCutsNo; i++) {
      if (kFALSE == ((TrackCut*) fCuts[i])->Pass(obj)) { result = kFALSE; }
    }
    Update(result, obj);
    return result;
  }

  Bool_t CutCollection::PassTwoTrack(TwoTrack* pair) {
    Bool_t result = kTRUE;
    for (int i = 0; i < fFastCutsNo; i++) {
      if (kFALSE == ((TwoTrackCut*) fFastCuts[i])->Pass(pair)) {
        ++fFailedFast;
        return kFALSE;
      }
    }
    ++fPassedFast;
    for (int i = 0; i < fSlowCutsNo; i++) {
      if (kFALSE == ((TwoTrackCut*) fCuts[i])->Pass(pair)) { result = kFALSE; }
    }
    Update(result, pair);
    return result;
  }

  Package* CutCollection::Report() const {
    Package* pack = new Package(this, kTRUE);
    switch (fMode) {
      case (ECutUpdate::kEvent): {
        pack->AddObject(new ParameterString("UpdateMode", "Event"));
      } break;
      case (ECutUpdate::kTrack): {
        pack->AddObject(new ParameterString("UpdateMode", "Track"));
      } break;
      case (ECutUpdate::kTwoTrack): {
        pack->AddObject(new ParameterString("UpdateMode", "TwoTrack"));
      } break;
      default: pack->AddObject(new ParameterString("UpdateMode", "Unknown")); break;
    }
    pack->AddObject(new ParameterInt("CollectionID", fCollectionID));
    pack->AddObject(new ParameterInt("CutMonitorNo", (int) fCutMonitors.size()));
    pack->AddObject(new ParameterInt("CutNo", (int) fCuts.size()));
    pack->AddObject(new ParameterULong64("PassedFast", fPassedFast, '+'));
    pack->AddObject(new ParameterULong64("FailedFast", fFailedFast, '+'));
    pack->AddObject(new ParameterULong64("PassedSlow", fPassedSlow, '+'));
    pack->AddObject(new ParameterULong64("FailedSlow", fFailedSlow, '+'));
    if (fDummy) {
      pack->AddObject(new ParameterString("State", "Dummy"));
    } else {
      pack->AddObject(new ParameterString("State", "Normal"));
    }

    auto MakeList = [](TString name, const CutCollectionLinks& col) {
      TList* list = new TList();
      list->SetOwner(kTRUE);
      list->SetName(name);
      for (int i = 0; i < col.GetSize(); i++) {
        list->AddAt(new ParameterInt(Form("%i", i), col.GetAddr(i)), i);
      }
      return list;
    };
    int used = 0;
    if (fNext.IsUsed()) used++;
    if (fNextBckg.IsUsed()) used++;
    pack->AddObject(new ParameterInt("NextLayers", used));
    if (fNext.IsUsed()) pack->AddObject(MakeList("NextObj_0", fNext));
    if (fNextBckg.IsUsed()) pack->AddObject(MakeList("NextObj_1", fNextBckg));

    used = 0;
    if (fPrev.IsUsed()) used++;
    if (fPrevBckg.IsUsed()) used++;

    pack->AddObject(new ParameterInt("PreviousLayers", used));
    if (fPrev.IsUsed()) pack->AddObject(MakeList("PrevObj_0", fPrev));
    if (fPrevBckg.IsUsed()) pack->AddObject(MakeList("PrevObj_1", fPrevBckg));

    TList* CutMonitorList = new TList();
    CutMonitorList->SetOwner(kTRUE);
    CutMonitorList->SetName("CutMonitorList");
    for (auto cutMon : fCutMonitors)
      CutMonitorList->Add(cutMon->Report());
    TList* CutList = new TList();
    CutList->SetOwner(kTRUE);
    CutList->SetName("CutList");
    for (auto cut : fCuts)
      CutList->Add(cut->Report());
    pack->AddObject(CutMonitorList);
    pack->AddObject(CutList);
    TList* CutList2 = new TList();
    CutList2->SetOwner(kTRUE);
    CutList2->SetName("FastCutList");
    for (auto cut : fFastCuts)
      CutList2->Add(cut->Report());
    pack->AddObject(CutList2);
    pack->AddObject(new ParameterInt("Step", fStep, '='));
    return pack;
  }

  CutCollection::CutCollection() : fMode(ECutUpdate::kNo), fCutContainerArr(0) {
    Cout::PrintInfo("CutCollection: default constructor of CutCollection should never be used !!", EInfo::kLowWarning);
  }

  CutCollection* CutCollection::MakeNewCopy(TObjArray** container) const {
    CutCollection* subcont = new CutCollection(container, this->fContainerSize, this->fMode, this->fCollectionID);
    for (auto mon : fCutMonitors) {
      subcont->fCutMonitors.push_back(mon->MakeCopy());
    }
    for (auto cut : fCuts) {
      subcont->fCuts.push_back(cut->MakeCopy());
    }
    for (auto cut : fFastCuts) {
      subcont->fFastCuts.push_back(cut->MakeCopy());
    }
    return subcont;
  }

  void CutCollection::MakeDummyCopy(const CutCollection* copy, Bool_t copy_high_links) {
    if (this == copy) return;
    if (fDummy == kFALSE) {
      for (auto i : fCutMonitors)
        delete i;
      for (auto i : fCuts)
        delete i;
      for (auto i : fFastCuts)
        delete i;
      fCutMonitors.clear();
      fFastCuts.clear();
      fCuts.clear();
    }
    fCutMonitors   = copy->fCutMonitors;
    fCuts          = copy->fCuts;
    fFastCuts      = copy->fFastCuts;
    fPassedSlow    = copy->fPassedSlow;
    fFailedSlow    = copy->fFailedSlow;
    fPassedFast    = copy->fPassedFast;
    fFailedFast    = copy->fPassedFast;
    fMode          = copy->fMode;
    fInit          = copy->fInit;
    fDummy         = copy->fDummy;
    fCollectionID  = copy->fCollectionID;
    fContainerSize = copy->fContainerSize;
    fFailedFast    = copy->fFailedFast;
    fFailedSlow    = copy->fFailedSlow;
    fPassedFast    = copy->fPassedFast;
    fPassedSlow    = copy->fPassedSlow;
    fCutMonitorsNo = copy->fCutMonitorsNo;
    fFastCutsNo    = copy->fFastCutsNo;
    fSlowCutsNo    = copy->fSlowCutsNo;
    if (copy->fPrev.IsUsed()) fPrev = copy->fPrev;
    if (copy->fPrevBckg.IsUsed()) fPrevBckg = copy->fPrevBckg;
    if (copy_high_links) {
      if (copy->fNext.IsUsed()) fNext = copy->fNext;
      if (copy->fNextBckg.IsUsed()) fNextBckg = copy->fNextBckg;
    }
    fDummy = kTRUE;
  }

  CutCollection::~CutCollection() {
    if (fDummy == kFALSE) {
      for (auto i : fCutMonitors)
        delete i;
      for (auto i : fCuts)
        delete i;
      for (auto i : fFastCuts)
        delete i;
    }
  }

  ULong64_t CutCollection::GetPassed(Option_t* opt) const {
    TString option = opt;
    if (option == "fast") {
      return fPassedFast;
    } else {
      return fPassedSlow;
    }
  }

  ULong64_t CutCollection::GetFailed(Option_t* opt) const {
    TString option = opt;
    if (option == "fast") {
      return fFailedFast;
    } else {
      return fFailedSlow;
    }
  }

  void CutCollection::MarkAsDummy() { fDummy = kTRUE; }

  void CutCollectionLinks::SafeInit() {
    if (fLinks.size() == 0) fLinks.push_back(0);
  }

  void CutCollectionLinks::AddAddr(Int_t addr) {
    if (addr < 0) return;
    fLinks.push_back(addr);
    fUsed = kTRUE;
  }
}  // namespace Hal
