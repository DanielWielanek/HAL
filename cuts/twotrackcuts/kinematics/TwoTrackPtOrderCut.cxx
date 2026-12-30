/*
 * TwoTrackPtOrderCut.cxx
 *
 *  Created on: 30 sie 2016
 *      Author: Daniel Wielanek
 *		E-mail: daniel.wielanek@gmail.com
 *		Warsaw University of Technology, Faculty of Physics
 */
#include "TwoTrackPtOrderCut.h"

#include "Track.h"
#include "TwoTrack.h"
namespace Hal {
  TwoTrackPtOrderCut::TwoTrackPtOrderCut() : TwoTrackCut(1) { SetUnitName("Sloer [bool]"); }

  Bool_t TwoTrackPtOrderCut::Pass(TwoTrack* pair) {
    const double pt1 = pair->GetTrack1()->GetMomentum().Pt();
    const double pt2 = pair->GetTrack2()->GetMomentum().Pt();
    SetValue(pt1 - pt2);
    if (!(pt1 > pt2)) return ForcedUpdate(kFALSE);
    return Validate();
  }

  TwoTrackPtOrderCut::~TwoTrackPtOrderCut() {}
}  // namespace Hal
