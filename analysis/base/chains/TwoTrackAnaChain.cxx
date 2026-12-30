/*
 * TwoTrackAnaChain.cxx
 *
 *  Created on: 26 sie 2016
 *      Author: Daniel Wielanek
 *		E-mail: daniel.wielanek@gmail.com
 *		Warsaw University of Technology, Faculty of Physics
 */

#include "TwoTrackAnaChain.h"

#include "Cout.h"
#include "CutContainer.h"
#include "DataFormatManager.h"
#include "EventAna.h"
#include "EventVirtualCut.h"
#include "MemoryMapManager.h"
#include "Package.h"
#include "Parameter.h"
#include "Std.h"
#include "TrackVirtualCut.h"
#include "TwoTrack.h"
#include "TwoTrackVirtualCut.h"

#include <TFile.h>
#include <TString.h>


namespace Hal {
  TwoTrackAnaChain::TwoTrackAnaChain(Bool_t use_background) : TwoTrackAna(use_background), fTaskNo(0), fTask(NULL) {
    if (use_background) { fBackgroundMode = kMixedPairs; }
  }

  TwoTrackAnaChain::TwoTrackAnaChain() : fTaskNo(0), fTask(NULL) {}

  void TwoTrackAnaChain::RemoveTask(Int_t no) {
    TwoTrackAna** temp = fTask;
    fTask              = new TwoTrackAna*[fTaskNo - 1];
    Int_t n            = 0;
    for (int i = 0; i < fTaskNo; i++) {
      if (i == no) continue;
      fTask[n] = temp[i];
      n++;
    }
    delete temp[no];
    fTaskNo--;
    delete[] temp;
  }

  void TwoTrackAnaChain::ProcessEvent() {
    for (int i = 0; i < fTaskNo; i++) {
      fTask[i]->fCurrentEvent             = fCurrentEvent;
      fTask[i]->fCurrentEventCollectionID = fCurrentEventCollectionID;
    }
    TwoTrackAna::ProcessEvent();
  }

  Package* TwoTrackAnaChain::Report() const {
    Package* pack = EventAna::Report();
    for (int i = 0; i < fTaskNo; i++) {
      pack->AddObject(new ParameterString("Subtask name", fTask[i]->ClassName()));
    }
    return pack;
  }

  void TwoTrackAnaChain::ProcessTrack() {
    for (int i = 0; i < fTaskNo; i++) {
      fTask[i]->fCurrentPairCollectionID = fCurrentPairCollectionID;
      fTask[i]->fCurrentTrack            = fCurrentTrack;
      fTask[i]->fTrackIndex              = fTrackIndex;
      fTask[i]->ProcessTrack();
    }
  }

  void TwoTrackAnaChain::AddAnalysis(TwoTrackAna* ana) {
    if (!ana->InheritsFrom("Hal::TwoTrackAna")) {
      Cout::PrintInfo("Tasks that doesn't inherit from TwoTrackAna cannot be processed "
                      "vy this task",
                      EInfo::kWarning);
    }
    if (ana->fTiers != fTiers) {
      Cout::PrintInfo(Form("Task that is added must have the same trier %s will not be added", ana->ClassName()),
                      EInfo::kWarning);
      return;
    }
    if (fTask == NULL) {
      fTask = new TwoTrackAna*[1];
      ana->MarkAsInChain();
      fTask[0] = ana;
      fTaskNo++;
    } else {
      for (int i = 0; i < fTaskNo; i++) {
        if (ana == fTask[i]) {
          Cout::PrintInfo("Task already added", EInfo::kError);
          return;
        }
      }
      TwoTrackAna** temp = fTask;
      fTask              = new TwoTrackAna*[fTaskNo + 1];
      for (int i = 0; i < fTaskNo; i++) {
        fTask[i] = temp[i];
      }
      ana->MarkAsInChain();
      fTask[fTaskNo] = ana;
      fTaskNo++;
      delete[] temp;
    }
  }

  void TwoTrackAnaChain::FinishTask() {
    Package* pack = Report();
    GoToDir("HalInfo");
    TDirectory* dir        = (TDirectory*) gFile;
    TDirectory* metadatata = (TDirectory*) dir->Get("HalInfo");
    GoToDir("HalPhysics");
    pack->Write(Form("AnaPackage_%i", GetTaskID()));
    if (pack) { delete pack; }
    for (int i = 0; i < fTaskNo; i++) {
      SynchronizeCutContainers(fTask[i], kFALSE);
      Package* subtask_pack = fTask[i]->Report();
      subtask_pack->Write(Form("AnaPackage_%i", fTask[i]->GetTaskID()));
      delete subtask_pack;
    }
    gFile->cd();
    Cout::PrintInfo(Form("%s done, writing results", this->ClassName()), EInfo::kInfo);
  }

  Task::EInitFlag TwoTrackAnaChain::Init() {
    Task::EInitFlag stat = TwoTrackAna::Init();
    if (stat == Task::EInitFlag::kSUCCESS) {
      DataFormatManager* dataManager = DataFormatManager::Instance();
      for (int i = 0; i < fTaskNo; i++) {
        fTask[i]->SetFormat(dataManager->GetNewEvent(GetTaskID()));
        SynchronizeCutContainers(fTask[i], kTRUE);
        if (fTask[i]->Init() != Task::EInitFlag::kSUCCESS) {
          RemoveTask(i);
          i--;
          continue;
        }
        LinkTask(fTask[i]);
      }
      return Task::EInitFlag::kSUCCESS;
    }
    return Task::EInitFlag::kFATAL;
  }

  void TwoTrackAnaChain::ProcessPair() {
    for (int i = 0; i < fTaskNo; i++) {
      fTask[i]->fCurrentPairCollectionID = fCurrentPairCollectionID;
      fTask[i]->ProcessPair();
    }
  }

  void TwoTrackAnaChain::ProcessPair2() {
    for (int i = 0; i < fTaskNo; i++) {
      fTask[i]->fCurrentPairCollectionID = fCurrentPairCollectionID;
      fTask[i]->ProcessPair2();
    }
  }

  void TwoTrackAnaChain::ProcessPair_Mixed() {
    for (int i = 0; i < fTaskNo; i++) {
      fTask[i]->fCurrentPairCollectionID = fCurrentPairCollectionID;
      fTask[i]->ProcessPair_Mixed();
    }
  }

  void TwoTrackAnaChain::ProcessPair2_Mixed() {
    for (int i = 0; i < fTaskNo; i++) {
      fTask[i]->fCurrentPairCollectionID = fCurrentPairCollectionID;
      fTask[i]->ProcessPair2_Mixed();
    }
  }

  void TwoTrackAnaChain::ProcessPair_Perfect() {
    for (int i = 0; i < fTaskNo; i++) {
      fTask[i]->fCurrentPairCollectionID = fCurrentPairCollectionID;
      fTask[i]->ProcessPair_Perfect();
    }
  }

  void TwoTrackAnaChain::ProcessPair2_Perfect() {
    for (int i = 0; i < fTaskNo; i++) {
      fTask[i]->fCurrentPairCollectionID = fCurrentPairCollectionID;
      fTask[i]->ProcessPair2_Perfect();
    }
  }

  void TwoTrackAnaChain::ProcessPair_Rotated() {
    for (int i = 0; i < fTaskNo; i++) {
      fTask[i]->fCurrentPairCollectionID = fCurrentPairCollectionID;
      fTask[i]->ProcessPair_Rotated();
    }
  }

  void TwoTrackAnaChain::ProcessPair2_Rotated() {
    for (int i = 0; i < fTaskNo; i++) {
      fTask[i]->fCurrentPairCollectionID = fCurrentPairCollectionID;
      fTask[i]->ProcessPair2_Rotated();
    }
  }

  void TwoTrackAnaChain::ProcessPair_Hemisphere() {
    for (int i = 0; i < fTaskNo; i++) {
      fTask[i]->fCurrentPairCollectionID = fCurrentPairCollectionID;
      fTask[i]->ProcessPair_Hemisphere();
    }
  }

  void TwoTrackAnaChain::ProcessPair2_Hemisphere() {
    for (int i = 0; i < fTaskNo; i++) {
      fTask[i]->fCurrentPairCollectionID = fCurrentPairCollectionID;
      fTask[i]->ProcessPair2_Hemisphere();
    }
  }

  void TwoTrackAnaChain::ProcessPair_ChargedId() {
    for (int i = 0; i < fTaskNo; i++) {
      fTask[i]->fCurrentPairCollectionID = fCurrentPairCollectionID;
      fTask[i]->ProcessPair_ChargedId();
    }
  }

  void TwoTrackAnaChain::ProcessPair_ChargedNId() {
    for (int i = 0; i < fTaskNo; i++) {
      fTask[i]->fCurrentPairCollectionID = fCurrentPairCollectionID;
      fTask[i]->ProcessPair_ChargedNId();
    }
  }

  void TwoTrackAnaChain::ProcessPair_Charged2() {
    for (int i = 0; i < fTaskNo; i++) {
      fTask[i]->fCurrentPairCollectionID = fCurrentPairCollectionID;
      fTask[i]->ProcessPair_Charged2();
    }
  }

  void TwoTrackAnaChain::ProcessPair2_Charged2() {
    for (int i = 0; i < fTaskNo; i++) {
      fTask[i]->fCurrentPairCollectionID = fCurrentPairCollectionID;
      fTask[i]->ProcessPair2_Charged2();
    }
  }

  void TwoTrackAnaChain::ProcessPair_Charged3() {
    for (int i = 0; i < fTaskNo; i++) {
      fTask[i]->fCurrentPairCollectionID = fCurrentPairCollectionID;
      fTask[i]->ProcessPair_Charged3();
    }
  }

  void TwoTrackAnaChain::ProcessPair2_Charged3() {
    for (int i = 0; i < fTaskNo; i++) {
      fTask[i]->fCurrentPairCollectionID = fCurrentPairCollectionID;
      fTask[i]->ProcessPair2_Charged3();
    }
  }

  void TwoTrackAnaChain::LinkTask(TwoTrackAna* ana) const {
    delete ana->fMemoryMap;
    ana->fMemoryMap     = fMemoryMap;
    ana->fCurrentEvent  = fCurrentEvent;
    ana->fCurrentTrack  = fCurrentTrack;
    ana->fCurrentTrack1 = fCurrentTrack1;
    ana->fCurrentTrack2 = fCurrentTrack2;
    if (fCurrentBackgroundPair) {
      delete ana->fCurrentBackgroundPair;
      ana->fCurrentBackgroundPair = fCurrentBackgroundPair;
    }
    delete ana->fCurrentSignalPair;
    ana->fCurrentSignalPair = fCurrentSignalPair;
    ana->fBackgroundMode    = fBackgroundMode;
  }

  void TwoTrackAnaChain::UnlinkTask(TwoTrackAna* ana) const {
    ana->fMemoryMap             = nullptr;
    ana->fCurrentEvent          = nullptr;
    ana->fCurrentTrack          = nullptr;
    ana->fCurrentTrack1         = nullptr;
    ana->fCurrentTrack2         = nullptr;
    ana->fCurrentBackgroundPair = nullptr;
    ana->fCurrentSignalPair     = nullptr;
  }

  void TwoTrackAnaChain::SynchronizeCutContainers(TwoTrackAna* ana, Bool_t /*end*/) const {
    ana->AddCut(EventVirtualCut(), Form("{%ix1}", fEventCollectionsNo));
    ana->fCutContainer->MakeDummyCopies(ECutUpdate::kEvent, fCutContainer, kTRUE);
    ana->AddCut(TrackVirtualCut(), Form("{%ix1}", fTrackCollectionsNo));
    ana->fCutContainer->MakeDummyCopies(ECutUpdate::kTrack, fCutContainer, kTRUE);
    ana->AddCut(TwoTrackVirtualCut(), Form("{%ix1}+sig", fTwoTrackCollectionsNo));
    ana->fCutContainer->MakeDummyCopies(ECutUpdate::kTwoTrack, fCutContainer, kTRUE);
    if (fTwoTrackCollectionsNoBackground > 0) {
      ana->AddCut(TwoTrackVirtualCut(), Form("{%ix1}+bckg", fTwoTrackCollectionsNo));
      ana->fCutContainer->MakeDummyCopies(ECutUpdate::kTwoTrackBackground, fCutContainer, kTRUE);
    }
    ana->SetMixSize(fMixSize);
  }

  TwoTrackAnaChain::~TwoTrackAnaChain() {
    for (int i = 0; i < fTaskNo; i++) {
      TwoTrackAnaChain::UnlinkTask(fTask[i]);
      delete fTask[i];
    }
    delete[] fTask;
  }
}  // namespace Hal
