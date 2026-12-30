/*
 * TrackTpcToFCut2.cxx
 *
 *  Created on: 17 lip 2018
 *      Author: Daniel Wielanek
 *		E-mail: daniel.wielanek@gmail.com
 *		Warsaw University of Technology, Faculty of Physics
 */
#include "TrackTpcToFThresholdlessCut.h"

#include "DataFormat.h"
#include "ExpTrack.h"

namespace Hal {
  TrackTpcToFThresholdlessCut::TrackTpcToFThresholdlessCut(TrackTpcCut* tpc, TrackToFMass2Cut* tof) : TrackTpcToFCut(tpc, tof) {}

  Bool_t TrackTpcToFThresholdlessCut::Pass(Track* tr) {
    TpcTrack* track_tpc = (TpcTrack*) ((ExpTrack*) tr)->GetDetTrack(DetectorID::kTPC);
    ToFTrack* track_tof = (ToFTrack*) ((ExpTrack*) tr)->GetDetTrack(DetectorID::kTOF);
    const Double_t m2   = track_tof->GetMass2();
    SetValue(m2, M2);
    SetValue(track_tpc->GetSigmaPion(), SigmaPion);
    SetValue(track_tpc->GetSigmaKaon(), SigmaKaon);
    SetValue(track_tpc->GetSigmaProton(), SigmaProton);
    SetValue(track_tpc->GetSigmaElectron(), SigmaElectron);
    SetValue(track_tpc->GetDeDx(), DeDx);
    SetValue(tr->GetCharge(), Charge);
    SetValue(track_tpc->GetNHits(), TpcHits);
    for (int par : {DeDx, Charge, TpcHits}) {
      const double val = GetValue(par);
      if (!(val >= GetMin(par) && val <= GetMax(par))) return ForcedUpdate(kFALSE);
    }
    Bool_t require_tof = kFALSE;
    for (int i = 0; i < 4; i++) {
      Int_t par      = i + SigmaPion;
      Double_t sigma = GetValue(par);
      if (par == fTpc->GetActiveSigma()) {  // active sigma veryfication
        if (!(sigma >= GetMin(par) && sigma <= GetMax(par))) return ForcedUpdate(kFALSE);
      } else {
        if (sigma > GetMin(par) && sigma < GetMax(par))  // overlapping dedx require tof
          require_tof = kTRUE;
      }
    }
    if (require_tof) {
      if (m2 == Hal::Const::DummyVal()) return ForcedUpdate(kFALSE);
      Bool_t good = fToF->Pass(tr);
      return ForcedUpdate(good);
    }
    return ForcedUpdate(kTRUE);
  }

  TrackTpcToFThresholdlessCut::~TrackTpcToFThresholdlessCut() {}
}  // namespace Hal
