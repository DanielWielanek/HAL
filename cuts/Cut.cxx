#include "Cut.h"

#include <RtypesCore.h>
#include <TClass.h>
#include <TObjArray.h>
#include <iostream>
#include <stddef.h>
#include <utility>

#include "Cout.h"
#include "DataFormatManager.h"
#include "Event.h"
#include "EventComplexCut.h"
#include "Package.h"
#include "Parameter.h"
#include "StdString.h"
#include "TrackComplexCut.h"
#include "TwoTrackComplexCut.h"

namespace Hal {
  Cut::Cut(const Int_t size, ECutUpdate update, TString group_flag) :
    TNamed(),
    fPassed(0),
    fFailed(0),
    fTotal(0),
    fSubCut(size),
    fCutSize(size),
    fInit(kFALSE),
    fIsCloned(kFALSE),
    fState(0),
    fCollectionID(0),
    fLabel(-1),
    fUpdateRatio(update),
    fWeight(1.0),
    fGroupFlag(group_flag) {}

  Cut::Cut(const Cut& cut) : TNamed(cut), fCutSize(cut.fCutSize), fUpdateRatio(cut.fUpdateRatio), fGroupFlag(cut.fGroupFlag) {
    this->fPassed       = cut.fPassed;
    this->fFailed       = cut.fFailed;
    this->fTotal        = cut.fTotal;
    this->fSubCut       = cut.fSubCut;
    this->fInit         = cut.fInit;
    this->fIsCloned     = cut.fIsCloned;
    this->fState        = cut.fState;
    this->fCollectionID = cut.fCollectionID;
    this->fWeight       = cut.fWeight;
    this->fLabel        = cut.fLabel;
  }

  void Cut::Reset() { fPassed = fFailed = fTotal = 0; }

  Bool_t Cut::Validate() {
    fTotal++;
    fState = fSubCut.Validate();
    if (fState) {
      fPassed++;
      return kTRUE;
    } else {
      fFailed++;
      return kFALSE;
    }
  }

  Bool_t Cut::AntiValidate() {
    fTotal++;
    fState = !fSubCut.Validate();
    if (fState) {
      fPassed++;
      return kTRUE;
    } else {
      fFailed++;
      return kFALSE;
    }
  }

  Bool_t Cut::ValidateAbs() {
    fTotal++;
    fState = fSubCut.ValidateAbs();
    if (fState) {
      fPassed++;
      return kTRUE;
    } else {
      fFailed++;
      return kFALSE;
    }
  }

  Bool_t Cut::ForcedUpdate(Bool_t state) {
    if (state) {
      ++fPassed;
      fState = 1;
    } else {
      ++fFailed;
      fState = 0;
    }
    ++fTotal;
    return state;
  }

  void Cut::SetMinAndMax(Double_t val, Int_t i) { SetMinMax(val, val, i); }

  void Cut::SetMinMax(Double_t min, Double_t max, Int_t i) {
    if (i >= fSubCut.GetSize() || i < 0) {
      Cout::PrintInfo(Form("Seting wrong parameter id (%i) in %s", i, ClassName()), EInfo::kError);
      return;
    }
    fSubCut.SetMin(min, i);
    fSubCut.SetMax(max, i);
  }

  Cut** Cut::MultiClone(Int_t no, Bool_t increment_collections) {
    Cut** array = new Cut*[no];
    for (int i = 0; i < no; i++) {
      array[i] = this->MakeCopy();
    }
    if (increment_collections) {
      for (int i = 0; i < no; i++) {
        array[i]->SetCollectionID(i);
      }
    }
    return array;
  }

  Package* Cut::Report() const {
    Package* pack = new Package(this);
    pack->AddObject(new ParameterInt("UpdateRatio", static_cast<Int_t>(fUpdateRatio)));
    pack->AddObject(new ParameterInt("CutSize", fCutSize));
    for (Int_t i = 0; i < fCutSize; i++) {
      pack->AddObject(new ParameterString(Form("UnitName_%i", i), fSubCut.GetUnit(i)));
      pack->AddObject(new ParameterDouble(Form("MinCut_%i", i), fSubCut.GetMin(i)));
      pack->AddObject(new ParameterDouble(Form("MaxCut_%i", i), fSubCut.GetMax(i)));
    }
    pack->AddObject(new ParameterULong64("Passed", fPassed, '+'));
    pack->AddObject(new ParameterULong64("Failed", fFailed, '+'));
    pack->AddObject(new ParameterULong64("Total", fTotal, '+'));
    pack->AddObject(new ParameterInt("CollectionID", fCollectionID));
    return pack;
  }

  TObjArray* Cut::Split(Int_t n, Int_t i, Double_t shift) const {
    if (i >= fCutSize) {
      Cout::PrintInfo(Form("Cannot split %s along %i", this->ClassName(), n), EInfo::kLowWarning);
      return nullptr;
    }
    if (n <= 1) {
      Cout::PrintInfo(Form("Cannot split %s into %i parts", this->ClassName(), i), EInfo::kLowWarning);
      return nullptr;
    }
    if (i < 0) {
      Cout::PrintInfo(Form("Cannot split into negative %s %i", this->ClassName(), i), EInfo::kLowWarning);
      return nullptr;
    }
    TObjArray* cuts_array = new TObjArray();
    Double_t tmin         = GetMin(i);
    Double_t tmax         = GetMax(i);
    Double_t step         = (tmax - tmin) / ((Double_t) n);
    for (int j = 0; j < n; j++) {
      Cut* copy    = this->MakeCopy();
      Double_t min = tmin + j * step;
      Double_t max = tmin + (j + 1) * step;
      if (shift > 0 && j != 0) {
        min += shift;
      } else if (shift < 0 && j != n - 1) {
        max += shift;
      }
      copy->SetMinMax(min, max, i);
      cuts_array->AddLast(copy);
    }
    return cuts_array;
  }

  void Cut::Print(Option_t* /*option*/) const {
    Cout::InStars(Form("Report %s", this->ClassName()));
    Cout::Text("Cut ranges", "M");
    Cout::Database({"Parameter name", "Min", "Max"});
    for (int i = 0; i < GetCutSize(); i++) {
      Cout::Database({GetUnit(i), Form("%4.2f", GetMin(i)), Form("%4.2f", GetMax(i))});
    }
    Cout::Text(Form("Passed %llu", GetPassed()), "M");
    Cout::Text(Form("Failed %llu", GetFailed()), "M");
  }

  Cut* Cut::MakeCopy(const CutOptions& opt) const {
    Cut* res = nullptr;
    if (opt.IsRe()) {
      if (auto* cut = dynamic_cast<const EventCut*>(this)) { res = new EventRealCut(*cut); }
      if (auto* cut = dynamic_cast<const TrackCut*>(this)) { res = new TrackRealCut(*cut); }
      if (auto* cut = dynamic_cast<const TwoTrackCut*>(this)) { res = new TwoTrackRealCut(*cut); }
      if (!res) { Hal::Cout::PrintInfo(Form("%s Make Copy problem", ClassName()), Hal::EInfo::kError); }
      return res;
    }
    if (opt.IsIm()) {
      if (auto* cut = dynamic_cast<const EventCut*>(this)) {
        res = new EventImaginaryCut(*cut);
        if (opt.IsNull()) static_cast<EventImaginaryCut*>(res)->AcceptNulls(opt.IsNull());
      }
      if (auto* cut = dynamic_cast<const TrackCut*>(this)) {
        res = new TrackImaginaryCut(*cut);
        if (opt.IsNull()) static_cast<TrackImaginaryCut*>(res)->AcceptNulls(opt.IsNull());
      }
      if (auto* cut = dynamic_cast<const TwoTrackCut*>(this)) {
        res = new TwoTrackImaginaryCut(*cut);
        if (opt.IsNull()) static_cast<TwoTrackImaginaryCut*>(res)->AcceptNulls(opt.IsNull());
      }
      if (!res) { Hal::Cout::PrintInfo(Form("%s Make Copy problem", ClassName()), Hal::EInfo::kError); }
      return res;
    }
    return (Cut*) MakeInnerCopy();
  }

  Cut& Cut::operator=(const Cut& other) {
    if (this == &other) return *this;
    if (other.fCutSize != this->fCutSize) return *this;
    if (other.fUpdateRatio != this->fUpdateRatio) return *this;
    fPassed       = other.fPassed;
    fFailed       = other.fFailed;
    fTotal        = other.fTotal;
    fSubCut       = other.fSubCut;
    fInit         = other.fInit;
    fIsCloned     = other.fIsCloned;
    fState        = other.fState;
    fCollectionID = other.fCollectionID;
    fWeight       = other.fWeight;
    fLabel        = other.fLabel;
    return *this;
  }

  Bool_t Cut::FormatEquals(TString format, Int_t format_id, EFormatDepth depth) const {
    if (depth == EFormatDepth::kAll) {  // default depth, check manually
      if (this->InheritsFrom("Hal::TwoTrackCut"))
        depth = EFormatDepth::kBuffered;
      else
        depth = EFormatDepth::kNonBuffered;
    }
    const Event* ev = DataFormatManager::Instance()->GetFormat(format_id, depth);
    if (!ev) return kFALSE;
    TString classname = ev->ClassName();
    if (classname.EqualTo(format))
      return kTRUE;
    else
      return kFALSE;
  }

  Bool_t Cut::FormatInhertis(TString format, Int_t format_id, EFormatDepth depth) const {
    if (depth == EFormatDepth::kAll) {  // default depth, check manually
      if (this->InheritsFrom("Hal::TwoTrackCut"))
        depth = EFormatDepth::kBuffered;
      else
        depth = EFormatDepth::kNonBuffered;
    }
    const Event* ev = DataFormatManager::Instance()->GetFormat(format_id, depth);
    if (!ev) return kFALSE;
    if (ev->InheritsFrom(format)) return kTRUE;
    return kFALSE;
  }

  TString Cut::CutName(Option_t* opt) const {
    CutOptions option(opt);
    TString name;
    TString className = ClassName();
    if (fLabel >= 0) className = Form("%s_%i", className.Data(), fLabel);
    if (option.IsRe()) {
      if (InheritsFrom("Hal::EventCut")) {
        name = Form("Hal::EventRealCut(%s)", className.Data());
      } else if (InheritsFrom("Hal::TrackCut")) {
        name = Form("Hal::TrackRealCut(%s)", className.Data());
      } else if (InheritsFrom("Hal::TwoTrackCut")) {
        name = Form("Hal::TwoTrackRealCut(%s)", className.Data());
      }
    } else if (option.IsIm()) {
      if (InheritsFrom("Hal::EventCut")) {
        name = Form("Hal::EventImaginaryCut(%s)", className.Data());
      } else if (InheritsFrom("Hal::TrackCut")) {
        name = Form("Hal::TrackImaginaryCut(%s)", className.Data());
      } else if (InheritsFrom("Hal::TwoTrackCut")) {
        name = Form("Hal::TwoTrackImaginaryCut(%s)", className.Data());
      }
    }
    if (name.Length() == 0) name = className;
    return name;
  }

  Bool_t Cut::InLimits(Int_t par) const {
    const Double_t val = GetValue(par);
    return val >= GetMin(par) && val <= GetMax(par);
  }

  EFormatType Cut::GetFormatType(Int_t taskId) const {
    EFormatDepth depth = EFormatDepth::kNonBuffered;
    if (GetUpdateRatio() == ECutUpdate::kTwoTrack || GetUpdateRatio() == ECutUpdate::kTwoTrackBackground) {
      depth = EFormatDepth::kBuffered;
    }
    auto event = Hal::DataFormatManager::Instance()->GetFormat(taskId, depth);
    if (!event) { return EFormatType::kUnknown; }
    return event->GetFormatType();
  }

  std::vector<std::pair<TString, Double_t>> Cut::GetBinLabels(Int_t /*par*/) const {
    std::vector<std::pair<TString, Double_t>> res;
    return res;
  }

  std::vector<TString> Cut::GetAxisBinLabels(Int_t /*int1*/) const {
    std::vector<TString> x;
    return x;
  }

  Cut* Cut::MakeInnerCopy() const {
    if (Hal::Cout::GetVerboseMode() == Hal::EInfo::kDebugInfo) {
      TClass* c = TClass::GetClass(ClassName());
      if (!c) {
        Hal::Cout::PrintInfo(Form("%s is not recognized as class", ClassName()), EInfo::kDebugInfo);
      } else {
        if (!c->HasDictionary()) { Hal::Cout::PrintInfo(Form("%s has no dictionary", ClassName()), EInfo::kDebugInfo); }
      }
    }
    return (Cut*) this->Clone();
  }

  void CutBackdoor::SetValue(Cut& cut, Double_t value, Int_t index) const { cut.SetValue(value, index); }

  void CutBackdoor::SetUnitName(Cut& cut, TString unitName, Int_t index) const { cut.SetUnitName(unitName, index); }

  Hal::Std::Triplet<Double_t> Cut::GetRecomenedAxisPar(Int_t par) const {
    auto res = GetAxisBinLabels(par);
    Hal::Std::Triplet<Double_t> trio;
    if (res.size() <= 1) return trio;
    Double_t low  = -0.5;
    Double_t high = -0.5 + res.size();
    trio.x        = res.size();
    trio.y        = low;
    trio.z        = high;
    return trio;
  }

}  // namespace Hal
