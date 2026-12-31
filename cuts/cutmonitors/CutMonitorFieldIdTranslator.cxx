/*
 * CutMonitorTranslator.cxx
 *
 *  Created on: 4 sie 2025
 *      Author: daniel
 */

#include "CutMonitorFieldIdTranslator.h"

#include "DataFormat.h"


namespace Hal {

  void CutMonitorFieldIdTranslator::SwitchToRe() {
    for (int i = 0; i < 3; i++) {
      if (!Hal::DataFieldID::IsRe(fFieldIds[i])) fFieldIds[i] += Hal::DataFieldID::ReStep;
    }
  }

  void CutMonitorFieldIdTranslator::SwitchToIm() {
    for (int i = 0; i < 3; i++) {
      if (!Hal::DataFieldID::IsIm(fFieldIds[i])) fFieldIds[i] += Hal::DataFieldID::ImStep;
    }
  }

  TString CutMonitorFieldIdTranslator::GetLogName(const TString& className, std::initializer_list<TString> names) const {
    TString result = className + "(";
    int i          = 0;
    for (const auto& name : names) {
      if (i > 0) result += ", ";
      if (name.IsNull() || name == "[]" || name == ",") {
        result += Form("ID=%i", GetFieldFull(i));
      } else {
        result += Form("%s[ID=%i]", name.Data(), GetFieldFull(i));
      }
      i++;
    }
    result += ")";
    return result;
  }

} /* namespace Hal */
