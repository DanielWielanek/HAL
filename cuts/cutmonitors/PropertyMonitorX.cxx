/*
 * CutMonitorObjectX.cxx
 *
 *  Created on: 21 sie 2020
 *      Author: Daniel Wielanek
 *		E-mail: daniel.wielanek@gmail.com
 *		Warsaw University of Technology, Faculty of Physics
 */

#include "PropertyMonitorX.h"

#include "ComplexEvent.h"
#include "ComplexTrack.h"
#include "Cout.h"
#include "CutMonitorComplex.h"
#include "DataFormat.h"
#include "DataFormatManager.h"
#include "Event.h"
#include "Package.h"
#include "Parameter.h"
#include "Std.h"
#include "StdString.h"

#include <TAttFill.h>
#include <TAxis.h>
#include <TString.h>
#include <iostream>


namespace Hal {
  void PropertyMonitorX::CreateHistograms() {
    TString title = Form("%s", Hal::Std::String::RemoveUnits(fXaxisName).Data());
    TString name  = "Passed";
    fHistoPassed  = new FastHist1D(name, title, fAxisBins[0], fAxisMin[0], fAxisMax[0]);
    fHistoPassed->SetXaxisName(fXaxisName);
    fHistoPassed->SetYaxisName(fYaxisName);
    fHistoPassed->SetFillColor(kGreen);
    name         = "Failed";
    fHistoFailed = (FastHist1D*) fHistoPassed->Clone(name);
    fHistoFailed->SetFillColor(kRed);
  }

  PropertyMonitorX::PropertyMonitorX(TString xLabel, TString yLabel, ECutUpdate update) :
    CutMonitorX(), fXaxisName(xLabel), fYaxisName(yLabel), fFormatType(EFormatType::kReco) {
    fUpdateRatio = update;
  }

  PropertyMonitorX::PropertyMonitorX(const PropertyMonitorX& other) : CutMonitorX(other) {
    fXaxisName  = other.fXaxisName;
    fYaxisName  = other.fYaxisName;
    fFormatType = other.fFormatType;
  }

  Bool_t PropertyMonitorX::AreSimilar(const CutMonitor& other) const {
    auto conv = dynamic_cast<const PropertyMonitorX*>(&other);
    if (!conv) return kFALSE;
    if (fXaxisName != conv->fXaxisName) return kFALSE;
    if (fYaxisName != conv->fYaxisName) return kFALSE;
    return CutMonitorX::AreSimilar(other);
  }

  Bool_t PropertyMonitorX::Init(Int_t task_id) {
    if (IsInitialized()) {
#ifdef HAL_DEBUG
      Cout::PrintInfo(Form("%s is initialized ", this->ClassName()), EInfo::kDebugInfo);
#endif
      return kFALSE;
    }
    const Event* ev = DataFormatManager::Instance()->GetFormat(task_id, EFormatDepth::kNonBuffered);
    fFormatType     = ev->GetFormatType();
    CreateHistograms();
    MarkAsInitialized();
    return kTRUE;
  }

  Package* PropertyMonitorX::Report() const {
    Package* report = CutMonitorX::Report();
    report->AddObject(new ParameterString("AxisX", fXaxisName));
    report->AddObject(new ParameterString("CutXName", "-"));
    report->AddObject(new ParameterDouble("CutXMin", 0));
    report->AddObject(new ParameterDouble("CutXMax", 0));
    report->AddObject(new ParameterInt("CutXAxis", 0));
    report->AddObject(new ParameterInt("CutXCollection", fCollectionID));
    return report;
  }

  TString PropertyMonitorX::GetLogName() const { return Form("%s(%s)", ClassName(), fXaxisName.Data()); }

  PropertyMonitorX& PropertyMonitorX::operator=(const PropertyMonitorX& other) {
    if (this != &other) {
      CutMonitorX::operator=(other);
      fXaxisName  = other.fXaxisName;
      fYaxisName  = other.fYaxisName;
      fFormatType = other.fFormatType;
    }
    return *this;
  }

  //========================================================================
  EventFieldMonitorX::EventFieldMonitorX(Int_t fieldID) :
    PropertyMonitorX("", "N_{events}", ECutUpdate::kEvent), fFieldID(fieldID) {
    fTranslator.SetFieldId(fFieldID, 0);
  }

  EventFieldMonitorX::EventFieldMonitorX(Int_t fieldID, std::initializer_list<Double_t> xAxis) : EventFieldMonitorX(fieldID) {
    SetAxisList(xAxis, 'x');
  }

  void EventFieldMonitorX::Update(Bool_t passed, TObject* obj) {
    Event* ev = (Event*) obj;
    ManualFill1D(ev->GetFieldVal(fFieldID), passed);
  }

  Bool_t EventFieldMonitorX::Init(Int_t task_id) {
    const Event* ev = DataFormatManager::Instance()->GetFormat(task_id, EFormatDepth::kNonBuffered);
    fXaxisName      = ev->GetFieldName(fTranslator.GetFieldFull(0));
    if (fXaxisName == "[]") {
      Hal::Cout::PrintInfo(Form("Cannot find event field for field X:ID = %i [%i]", fFieldID, fTranslator.GetFieldFull(0)),
                           EInfo::kError);
      return kFALSE;
    }
    return PropertyMonitorX::Init(task_id);
  }

  void EventFieldMonitorX::MakeComplexAxes(TString opt) {
    if (Hal::Std::String::FindParam(opt, "re")) fTranslator.SwitchToRe();
    if (Hal::Std::String::FindParam(opt, "im")) fTranslator.SwitchToIm();
  }

  //========================================================================
  TrackFieldMonitorX::TrackFieldMonitorX(Int_t fieldID) :
    PropertyMonitorX("", "N_{tracks}", ECutUpdate::kTrack), fFieldID(fieldID) {
    fTranslator.SetFieldId(fFieldID, 0);
  }

  TrackFieldMonitorX::TrackFieldMonitorX(Int_t fieldID, std::initializer_list<Double_t> xAxis) : TrackFieldMonitorX(fieldID) {
    SetAxisList(xAxis, 'x');
  }

  void TrackFieldMonitorX::Update(Bool_t passed, TObject* obj) {
    Track* tr = (Track*) obj;
    ManualFill1D(tr->GetFieldVal(fFieldID), passed);
  }

  Bool_t TrackFieldMonitorX::Init(Int_t task_id) {
    const Event* ev = DataFormatManager::Instance()->GetFormat(task_id, EFormatDepth::kNonBuffered);
    auto tr         = std::unique_ptr<Track>(ev->GetNewTrack());
    auto event      = std::unique_ptr<Event>(ev->GetNewEvent());
    tr->SetEvent(event.get());
    fXaxisName = tr->GetFieldName(fTranslator.GetFieldFull(0));
    if (fXaxisName == "[]") {
      Hal::Cout::PrintInfo(Form("Cannot find track field for field X:ID = %i [%i]", fFieldID, fTranslator.GetFieldFull(0)),
                           EInfo::kError);
      return kFALSE;
    }
    return kFALSE;

    return PropertyMonitorX::Init(task_id);
  }

  TString EventFieldMonitorX::GetLogName() const { return fTranslator.GetLogName(ClassName(), {fXaxisName}); }

  TString TrackFieldMonitorX::GetLogName() const { return fTranslator.GetLogName(ClassName(), {fXaxisName}); }

  Bool_t EventFieldMonitorX::AreSimilar(const CutMonitor& other) const {
    auto monitor = dynamic_cast<const EventFieldMonitorX*>(&other);
    if (!monitor) return kFALSE;
    if (fTranslator.GetFieldFull(0) != monitor->fTranslator.GetFieldFull(0)) return kFALSE;
    return CutMonitorX::AreSimilar(other);
  }

  Bool_t TrackFieldMonitorX::AreSimilar(const CutMonitor& other) const {
    auto monitor = dynamic_cast<const TrackFieldMonitorX*>(&other);
    if (!monitor) return kFALSE;
    if (fTranslator.GetFieldFull(0) != monitor->fTranslator.GetFieldFull(0)) return kFALSE;
    return CutMonitorX::AreSimilar(other);
  }

  void TrackFieldMonitorX::MakeComplexAxes(TString opt) {
    if (Hal::Std::String::FindParam(opt, "re")) fTranslator.SwitchToRe();
    if (Hal::Std::String::FindParam(opt, "im")) fTranslator.SwitchToIm();
  }

}  // namespace Hal
