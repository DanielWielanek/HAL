/*
 * OTFReader.cxx
 *
 *  Created on: 28 maj 2022
 *      Author: Daniel Wielanek
 *		E-mail: daniel.wielanek@gmail.com
 *		Warsaw University of Technology, Faculty of Physics
 */

#include "OTFReader.h"
#include "OTFComplexEvent.h"
#include "OTFMcEvent.h"
#include "OTFRecoEvent.h"

#include "Cout.h"
#include "DataManager.h"
#include "Event.h"
#include "McTrack.h"
#include "OTFData.h"
#include "Std.h"

#include <TDatabasePDG.h>
#include <TLorentzVector.h>
#include <TMath.h>
#include <TMathBase.h>
#include <TParticlePDG.h>
#include <TRandom.h>
#include <TString.h>

namespace HalOTF {
  Reader::Reader() : fMcEvent(nullptr), fRecoEvent(nullptr) {}

  Hal::Task::EInitFlag Reader::Init() {
    fMcEvent              = new OTF::McEvent();
    fRecoEvent            = new OTF::RecoEvent();
    Hal::DataManager* mng = Hal::DataManager::Instance();
    if (mng->GetObject("OTF::McEvent.")) {  // branch exists
      fMcEvent   = (OTF::McEvent*) mng->GetObject("OTF::McEvent.");
      fRecoEvent = (OTF::RecoEvent*) mng->GetObject("OTF::RecoEvent.");
    }
    if (!fMcEvent) {
      Hal::Cout::PrintInfo(Form("%s %d lack of mc-event", __FILE__, __LINE__), Hal::EInfo::kError);
      return Hal::Task::EInitFlag::kERROR;
    }
    if (!fRecoEvent) {
      Hal::Cout::PrintInfo(Form("%s %d lack of reco-event", __FILE__, __LINE__), Hal::EInfo::kError);
      return Hal::Task::EInitFlag::kERROR;
    }

    switch (fTranslate) {
      case Hal::EFormatType::kSim: {
        if (mng->GetObject("HalOTF::McEvent.")) {
          return Hal::Task::EInitFlag::kERROR;
        } else {
          fHalMcEvent = new HalOTF::McEvent();
          mng->Register(Hal::Const::DefaultBranchName(), "HalEvents", fHalMcEvent, kFALSE);
          fTranslateInterface = fHalMcEvent->CreateInterface();
        }
      } break;
      case Hal::EFormatType::kReco: {
        if (mng->GetObject("HalOTF::RecoEvent.")) {
          return Hal::Task::EInitFlag::kERROR;
        } else {
          fHalRecoEvent = new HalOTF::RecoEvent();
          mng->Register(Hal::Const::DefaultBranchName(), "HalEvents", fHalRecoEvent, kFALSE);
          fTranslateInterface = fHalRecoEvent->CreateInterface();
        }
      } break;
      case Hal::EFormatType::kComplexReco: {
        if (mng->GetObject("HalOTF::ComplexEvent.")) {
          return Hal::Task::EInitFlag::kERROR;
        } else {
          fHalComplexEvent = new HalOTF::ComplexEvent();
          mng->Register(Hal::Const::DefaultBranchName(), "HalEvents", fHalComplexEvent, kFALSE);
          fTranslateInterface = fHalComplexEvent->CreateInterface();
        }
      } break;
      default: Hal::Cout::PrintInfo(Form("Translation not set for %s", ClassName()), Hal::EInfo::kWarning); break;
    }
    if (fTranslateInterface) fTranslateInterface->ConnectToTree(Hal::EventInterface::eMode::kRead);
    return Hal::Task::EInitFlag::kSUCCESS;
  }

  void Reader::Exec(Option_t* /*opt*/) {

    switch (fTranslate) {
      case Hal::EFormatType::kSim: {
        fHalMcEvent->Update(fTranslateInterface);
      } break;
      case Hal::EFormatType::kReco: {
        fHalRecoEvent->Update(fTranslateInterface);
      } break;
      case Hal::EFormatType::kComplexReco: {
        fHalComplexEvent->Update(fTranslateInterface);
      } break;
      default: break;
    }
  }

  Reader::~Reader() {}

  void Reader::Translate(TString opt) {
    Int_t flag = 0;
    if (Hal::Std::String::FindParam(opt, "sim")) { flag = 1; }
    if (Hal::Std::String::FindParam(opt, "reco")) { flag += 2; }
    switch (flag) {
      case 1: fTranslate = Hal::EFormatType::kSim; break;
      case 2: fTranslate = Hal::EFormatType::kReco; break;
      case 3: fTranslate = Hal::EFormatType::kComplexReco; break;
    }
  }

  void Reader::Translate(Hal::EFormatType opt) { fTranslate = opt; }

}  // namespace HalOTF
