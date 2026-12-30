/*
 * PairEtaPtCut.cxx
 *
 *  Created on: 2 sie 2021
 *      Author: Daniel Wielanek
 *		E-mail: daniel.wielanek@gmail.com
 *		Warsaw University of Technology, Faculty of Physics
 */
#include "PairEtaPtCut.h"

#include "Track.h"
#include "TwoTrack.h"
#include <TMath.h>

namespace Hal {
  PairEtaPtCut::PairEtaPtCut() : TwoTrackCut(2) {
    SetUnitName("#eta_{pair} []", 0);
    SetUnitName("p_{T pair} [GeV/c]", 1);
  }

  Bool_t PairEtaPtCut::Pass(TwoTrack* pair) {
    const auto& p1 = pair->GetTrack1()->GetMomentum();
    auto p2        = pair->GetTrack2()->GetMomentum();
    switch (pair->GetPairType()) {
      case TwoTrack::kRotated: p2.SetXYZT(-p2.X(), -p2.Y(), p2.Z(), p2.T()); break;
      case TwoTrack::kHemishpere: p2.SetXYZT(-p2.X(), -p2.Y(), -p2.Z(), p2.T()); break;
      default: break;
    }
    const auto p = p1 + p2;
    SetValue(p.Eta(), Eta);
    SetValue(p.Pt(), Pt);

    return Validate();
  }

  PairEtaPtCut::~PairEtaPtCut() {}
}  // namespace Hal
