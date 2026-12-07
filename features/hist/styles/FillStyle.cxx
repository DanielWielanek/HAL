/*
 * FillStyle.cxx
 *
 *  Created on: 30 lip 2024
 *      Author: daniel
 */

#include "FillStyle.h"

#include <TString.h>
#include <TStyle.h>

#include "Std.h"
#include "XMLNode.h"

namespace Hal {
  FillStyle::FillStyle(TString style) {
    if (Hal::Std::String::FindParam(style, Std::PredefinedStyle::Default(), kTRUE)) { SetStyle(0); }
  }
  void FillStyle::SetColor(Int_t val) { SetI(EBitFlag::kColor, val); }

  void FillStyle::SetStyle(Int_t val) { SetI(EBitFlag::kStyle, val); }

  Int_t FillStyle::GetColor() const { return GetI(EBitFlag::kColor); }

  Int_t FillStyle::GetStyle() const { return GetI(EBitFlag::kStyle); }

  void FillStyle::ExportToXML(XMLNode& node) const {

    if (Find(EBitFlag::kColor)) node.AddAttrib("Color", Form("%i", GetI(EBitFlag::kColor)));
    if (Find(EBitFlag::kStyle)) node.AddAttrib("Style", Form("%i", GetI(EBitFlag::kStyle)));
  }

  void FillStyle::ImportFromXML(const XMLNode& node) {

    if (auto& atr = node.GetAttrib("Color"); !atr.IsNull()) {
      int x = atr.GetValue().Atoi();
      SetColor(x);
    }
    if (auto& atr = node.GetAttrib("Style"); !atr.IsNull()) {
      int x = atr.GetValue().Atoi();
      SetStyle(x);
    }
  }

  void FillStyle::SetGlobal(TString opt) const {
    if (Hal::Std::String::FindParam(opt, "hist")) {
      if (Find(EBitFlag::kColor)) gStyle->SetHistFillColor(GetI(EBitFlag::kColor));
      if (Find(EBitFlag::kStyle)) gStyle->SetHistFillStyle(GetI(EBitFlag::kStyle));
    } else if (Hal::Std::String::FindParam(opt, "pad")) {
      if (Find(EBitFlag::kColor)) gStyle->SetFrameFillColor(GetI(EBitFlag::kColor));
      if (Find(EBitFlag::kStyle)) gStyle->SetFrameFillStyle(GetI(EBitFlag::kStyle));
    } else if (Hal::Std::String::FindParam(opt, "leg")) {
      if (Find(EBitFlag::kColor)) gStyle->SetLegendFillColor(GetI(EBitFlag::kColor));
#if ROOT_VERSION_CODE < ROOT_VERSION(6, 32, 0)
      if (Find(EBitFlag::kStyle)) gStyle->SetLegendFillStyle(GetI(EBitFlag::kStyle));
#endif
    } else {
      if (Find(EBitFlag::kColor)) gStyle->SetFillColor(GetI(EBitFlag::kColor));
      if (Find(EBitFlag::kStyle)) gStyle->SetFillStyle(GetI(EBitFlag::kStyle));
    }
  }

  void FillStyle::ApplyDirect(TAttFill& fill) const {
    if (Find(EBitFlag::kColor)) fill.SetFillColor(GetI(EBitFlag::kColor));
    if (Find(EBitFlag::kStyle)) fill.SetFillStyle(GetI(EBitFlag::kColor));
  }

} /* namespace Hal */
