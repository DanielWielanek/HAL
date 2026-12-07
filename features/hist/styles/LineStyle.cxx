/*
 * LineStyle.cxx
 *
 *  Created on: 30 lip 2024
 *      Author: daniel
 */

#include "LineStyle.h"

#include <RtypesCore.h>
#include <TString.h>
#include <TStyle.h>

#include "Std.h"
#include "XMLNode.h"

namespace Hal {

  void LineStyle::SetColor(Int_t val) { SetI(EBitFlag::kColor, val); }

  void LineStyle::SetWidth(Int_t val) { SetI(EBitFlag::kWidth, val); }

  void LineStyle::SetStyle(Int_t val) { SetI(EBitFlag::kStyle, val); }

  Int_t LineStyle::GetColor() const { return GetI(EBitFlag::kColor); }

  Int_t LineStyle::GetWidth() const { return GetI(EBitFlag::kWidth); }

  Int_t LineStyle::GetStyle() const { return GetI(EBitFlag::kStyle); }

  void LineStyle::ExportToXML(XMLNode& node) const {

    if (Find(EBitFlag::kColor)) node.AddAttrib("Color", Form("%i", GetI(EBitFlag::kColor)));
    if (Find(EBitFlag::kWidth)) node.AddAttrib("Width", Form("%i", GetI(EBitFlag::kWidth)));
    if (Find(EBitFlag::kStyle)) node.AddAttrib("Style", Form("%i", GetI(EBitFlag::kStyle)));
  }

  void LineStyle::ImportFromXML(const XMLNode& node) {

    if (auto& atr = node.GetAttrib("Color"); !atr.IsNull()) {
      int x = atr.GetValue().Atoi();
      SetColor(x);
    }
    if (auto& atr = node.GetAttrib("Width"); !atr.IsNull()) {
      int x = atr.GetValue().Atoi();
      SetWidth(x);
    }
    if (auto& atr = node.GetAttrib("Style"); !atr.IsNull()) {
      int x = atr.GetValue().Atoi();
      SetStyle(x);
    }
  }

  void LineStyle::SetGlobal(TString opt) const {
    if (Hal::Std::String::FindParam(opt, "hist")) {
      if (Find(EBitFlag::kColor)) gStyle->SetHistLineColor(GetI(EBitFlag::kColor));
      if (Find(EBitFlag::kWidth)) gStyle->SetHistLineWidth(GetI(EBitFlag::kWidth));
      if (Find(EBitFlag::kStyle)) gStyle->SetHistLineStyle(GetI(EBitFlag::kStyle));
    } else if (Hal::Std::String::FindParam(opt, "func")) {
      if (Find(EBitFlag::kColor)) gStyle->SetFuncColor(GetI(EBitFlag::kColor));
      if (Find(EBitFlag::kWidth)) gStyle->SetFuncWidth(GetI(EBitFlag::kWidth));
      if (Find(EBitFlag::kStyle)) gStyle->SetFuncStyle(GetI(EBitFlag::kStyle));
    } else {
      if (Find(EBitFlag::kColor)) gStyle->SetLineColor(GetI(EBitFlag::kColor));
      if (Find(EBitFlag::kWidth)) gStyle->SetLineWidth(GetI(EBitFlag::kWidth));
      if (Find(EBitFlag::kStyle)) gStyle->SetLineStyle(GetI(EBitFlag::kStyle));
    }
  }

  void LineStyle::ApplyDirect(TAttLine& line) const {
    if (Find(EBitFlag::kColor)) line.SetLineColor(GetI(EBitFlag::kColor));
    if (Find(EBitFlag::kWidth)) line.SetLineWidth(GetI(EBitFlag::kWidth));
    if (Find(EBitFlag::kStyle)) line.SetLineStyle(GetI(EBitFlag::kStyle));
  }

  LineStyle::LineStyle(TString style) {
    Int_t col;
    if (Hal::Std::String::FindParam(style, Std::PredefinedStyle::Black(), kTRUE)) { SetColor(kWhite); }
    if (Hal::Std::String::FindParam(style, Std::PredefinedStyle::Default(), kTRUE)) { SetColor(kBlack); }
    if (GetSimpleColor(col, style)) { SetColor(col); }
  }

} /* namespace Hal */
