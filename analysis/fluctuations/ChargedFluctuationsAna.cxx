/*
 * FluctuationsAna.cxx
 *
 *  Created on: 31 sie 2017
 *      Author: Daniel Wielanek
 *		E-mail: daniel.wielanek@gmail.com
 *		Warsaw University of Technology, Faculty of Physics
 */

#include "ChargedFluctuationsAna.h"

#include "Cout.h"
#include "CutContainer.h"
#include "CutOptions.h"
#include "CutsAndMonitors.h"
#include "DataFormat.h"
#include "DataFormatManager.h"
#include "Event.h"
#include "EventVirtualCut.h"
#include "MemoryMapManager.h"
#include "Package.h"
#include "Std.h"
#include "TrackCut.h"

#include <TCollection.h>
#include <TList.h>
#include <TPRegexp.h>


namespace Hal {
  ChargedFluctuationsAna::ChargedFluctuationsAna() :
    fBins(1000),
    fMin(0),
    fMax(1000),
    fEventBins(1),
    fEventPar(DataFieldID::Event::EBasic::kEventZero),
    fTrackColsHalf(0),
    fEventMin(-0.5),
    fEventMax(0.5),
    fHistogram(nullptr) {}

  void ChargedFluctuationsAna::ProcessEvent() {
    Int_t step          = fCurrentEventCollectionID * 8;
    Double_t evProperty = fCurrentEvent->GetFieldVal(fEventPar);
    for (int j = 0; j < fTrackColsHalf * 2; j++) {
      fCounts[j] = 0;
    }

    for (int i = 0; i < fMemoryMap->GetTemporaryTotalTracksNo(); i++) {
      fCurrentTrack = fCurrentEvent->GetTrack(i);
      for (int j = 0; j < fTrackColsHalf * 2; j++) {
        if (fCutContainer->PassTrack(fCurrentTrack, j + step)) ++fCounts[j];
      }
    }
    for (int j = 0; j < fTrackColsHalf; j++) {
      fHistogram->Fill(fCurrentEventCollectionID, j, fCounts[2 * j], fCounts[2 * j + 1], evProperty);
    }
  }

  Task::EInitFlag ChargedFluctuationsAna::Init() {
    if (TrackAna::Init() == Task::EInitFlag::kFATAL) return Task::EInitFlag::kFATAL;
    fTrackColsHalf = fCutContainer->GetTrackCollectionsNo() / fCutContainer->GetEventCollectionsNo();
    if (fTrackColsHalf != 8) {
      Cout::PrintInfo("ChargedFluctuationsAna requires exactly 8 track collections per event collection", EInfo::kError);
      return Task::EInitFlag::kFATAL;
    }
    fCounts.resize(fTrackColsHalf);
    fTrackColsHalf = fTrackColsHalf / 2;
    fHistogram     = new HistogramManager_2_3D<TH3D>();
    fHistogram->Init(fEventCollectionsNo, fTrackColsHalf, fBins, fMin, fMax, fBins, fMin, fMax, fEventBins, fEventMin, fEventMax);
    const Event* ev = DataFormatManager::Instance()->GetFormat(GetTaskID());
    TString parName = ev->GetFieldName(fEventPar);
    for (int i = 0; i < fEventCollectionsNo; i++) {
      TString eventName = Form("Event [%i]", i);
      if (i < (int) fEventLabels.size()) { eventName = fEventLabels[i]; }
      for (int j = 0; j < fTrackColsHalf; j++) {
        Int_t posColl      = 2 * j;
        Int_t negColl      = 2 * j + 1;
        TString trackNameA = Form("Track [%i]", posColl);
        TString trackNameB = Form("Track [%i]", negColl);
        if (posColl < (int) fTrackLabels.size()) { trackNameA = fTrackLabels[posColl]; }
        if (negColl < (int) fTrackLabels.size()) { trackNameB = fTrackLabels[negColl]; }

        TH3D* h = fHistogram->At(i, j);
        h->SetTitle(Form("%s %s vs %s", eventName.Data(), trackNameA.Data(), trackNameB.Data()));
        h->SetName(h->GetTitle());
        h->GetXaxis()->SetTitle(Form("N_{%s}", trackNameA.Data()));
        h->GetYaxis()->SetTitle(Form("N_{%s}", trackNameB.Data()));
        h->GetZaxis()->SetTitle(Form("%s", parName.Data()));
      }
    }
    return Task::EInitFlag::kSUCCESS;
  }

  Package* ChargedFluctuationsAna::Report() const {
    Package* report = TrackAna::Report();
    for (int i = 0; i < fHistogram->GetSize(); i++) {
      for (int j = 0; j < fHistogram->Get(i)->GetSize(); j++) {
        report->AddObject(fHistogram->At(i, j)->Clone());
      }
    }
    return report;
  }

  void ChargedFluctuationsAna::SetTrackHistogramAxis(Int_t bins, Double_t min, Double_t max) {
    fBins = bins;
    fMin  = min;
    fMax  = max;
  }

  void ChargedFluctuationsAna::CheckCutContainerCollections() {
    fEventCollectionsNo = fCutContainer->GetEventCollectionsNo();
    fTrackCollectionsNo = fCutContainer->GetTrackCollectionsNo();
    if (fEventCollectionsNo == 0) { AddCut(EventVirtualCut()); }
    if (fTrackCollectionsNo % 2 == 0) {
      for (int i = 1; i < fEventCollectionsNo; i++) {
        for (int j = 0; j < fTrackCollectionsNo; j++) {
          fCutContainer->ReplicateCollection(ECutUpdate::kTrack, j, fTrackCollectionsNo * i + j);
        }
      }
    } else {
      Cout::PrintInfo("wrong number of track collections, this might result in crash", EInfo::kError);
    }
  }

  TString ChargedFluctuationsAna::HistoTitle(Int_t id, TString pattern) const {
    return Form("%s [%i];dN/%s^{+};dN/d%s^{-}", pattern.Data(), id, pattern.Data(), pattern.Data());
  }

  TString ChargedFluctuationsAna::HistoName(Int_t id, TString pattern) const {
    return Form("Distribution of %s in [%i]", pattern.Data(), id);
  }


  void ChargedFluctuationsAna::AddCut(const Cut& cut, Option_t* opt) {
    if (cut.InheritsFrom("Hal::TrackCut")) return;
    TrackAna::AddCut(cut, opt);
  }

  ChargedFluctuationsAna::~ChargedFluctuationsAna() {
    if (fHistogram) { delete fHistogram; }
  }


  void ChargedFluctuationsAna::SetEventLabels(const std::initializer_list<TString>& init) {
    std::initializer_list<TString>::iterator it;
    for (it = init.begin(); it != init.end(); ++it) {
      fEventLabels.push_back(*it);
    }
  }

  void ChargedFluctuationsAna::SetTrackLabels(const std::initializer_list<TString>& init) {
    std::initializer_list<TString>::iterator it;
    for (it = init.begin(); it != init.end(); ++it) {
      fTrackLabels.push_back(*it);
    }
  }

  void ChargedFluctuationsAna::SetEventHistogramAxis(Int_t bins, Double_t min, Double_t max) {
    fEventBins = bins;
    fEventMin  = min;
    fEventMax  = max;
  }

  void ChargedFluctuationsAna::AddCut(const TrackCut& pos, const TrackCut& neg, Option_t* opt) {
    const auto posIDs = CutOptions(opt, pos.GetCollectionID()).GetCollectionsIds();
    const auto negIDs = CutOptions(opt, neg.GetCollectionID()).GetCollectionsIds();
    if (posIDs.size() != negIDs.size()) {
      Cout::PrintInfo("Incompatible number of collections", EInfo::kError);
      return;
    }
    for (size_t i = 0; i < posIDs.size(); i++) {
      if (posIDs[i] < 0 || posIDs[i] > 6 || posIDs[i] % 2 != 0 || negIDs[i] != posIDs[i] + 1) {
        Cout::PrintInfo("Invalid pair of collection IDs", EInfo::kError);
        return;
      }
    }
    TrackAna::AddCut(pos, opt);
    TrackAna::AddCut(neg, opt);
  }

  void ChargedFluctuationsAna::SetEventprop(Int_t evProp) { fEventPar = evProp; }

  void ChargedFluctuationsAna::AddCutsAndMonitors(const CutsAndMonitors& posTrack,
                                                  const CutsAndMonitors& negTrack,
                                                  Option_t* /*opt*/) {
    if (posTrack.GetNCuts() == 0 || negTrack.GetNCuts() == 0) {
      Cout::PrintInfo("ChargedFluctuationsAna: Empty cut collection", EInfo::kError);
      return;
    }
    if (posTrack.GetCut(0)->GetCollectionID() == negTrack.GetCut(0)->GetCollectionID()) {
      Cout::PrintInfo("cannot add two cuts with the same collection ID by NicaChargedFluctuationsAna::AddCut!",
                      EInfo::kLowWarning);
    }
    if (TMath::Abs(posTrack.GetCut(0)->GetCollectionID() - negTrack.GetCut(0)->GetCollectionID()) != 1) {
      Cout::PrintInfo("cannot add two cuts with delta collection ID!=1 by NicaChargedFluctuationsAna::AddCut!",
                      EInfo::kLowWarning);
    }
    for (int iCut = 0; iCut < posTrack.GetNCuts(); iCut++) {
      TrackAna::AddCut(*posTrack.GetCut(iCut), posTrack.GetCutOption(iCut));
    }
    for (int iCut = 0; iCut < negTrack.GetNCuts(); iCut++) {
      TrackAna::AddCut(*negTrack.GetCut(iCut), negTrack.GetCutOption(iCut));
    }
    for (int iMon = 0; iMon < posTrack.GetNCutMonitors(); iMon++) {
      TrackAna::AddCutMonitor(*posTrack.GetMonitor(iMon), posTrack.GetCutMonitorOption(iMon));
    }
    for (int iMon = 0; iMon < negTrack.GetNCutMonitors(); iMon++) {
      TrackAna::AddCutMonitor(*negTrack.GetMonitor(iMon), negTrack.GetCutMonitorOption(iMon));
    }
  }

}  // namespace Hal
