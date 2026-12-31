/*
 * SameMotherCut.cxx
 *
 *  Created on: 2 kwi 2024
 *      Author: daniel
 */

#include "SameMotherMcCut.h"

#include "DataFormatManager.h"
#include "Event.h"
#include "McTrack.h"
#include "TwoTrack.h"

namespace Hal {

  SameMotherMcCut::SameMotherMcCut() : TwoTrackMcCut(1) {
    SetUnitName("SameMother", 0);
    SetMinAndMax(1, 0);
  }

  Bool_t SameMotherMcCut::Pass(TwoTrack* pair) {
    auto tr1 = (Hal::McTrack*) pair->GetTrack1();
    auto tr2 = (Hal::McTrack*) pair->GetTrack2();
    SetValue(0);
    if (tr1->GetMotherIndex() < 0) { return ForcedUpdate(false); }
    if (tr1->GetMotherIndex() == tr2->GetMotherIndex()) {
      if (tr1->GetEvent() == tr2->GetEvent()) {
        SetValue(1);
        return ForcedUpdate(true);
      }
    }
    return ForcedUpdate(false);
  }

} /* namespace Hal */
