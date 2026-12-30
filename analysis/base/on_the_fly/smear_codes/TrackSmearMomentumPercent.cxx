/*
 * TrackSmearMomentumPercent.cxx
 *
 *  Created on: 8 gru 2015
 *      Author: Daniel Wielanek
 *		E-mail: daniel.wielanek@gmail.com
 *		Warsaw University of Technology, Faculty of Physics
 */

#include "TrackSmearMomentumPercent.h"

#include <TLorentzVector.h>
#include <TMath.h>
#include <TRandom.h>

#include "ComplexTrack.h"
#include "McTrack.h"
#include "Package.h"
#include "Parameter.h"
#include "Track.h"


namespace Hal {
  TrackSmearMomentumPercent::TrackSmearMomentumPercent() :
    TrackSmear(), fPxSmear(0.0), fPySmear(0.0), fPzSmear(0.0), fPtSmear(0.0), fSmearMode(0) {}

  void TrackSmearMomentumPercent::SetMomentumSmear(Double_t pt, Double_t pz) {
    fSmearMode = ESmearMode::kPtPz;
    fPtSmear   = pt * 0.01;
    fPzSmear   = pz * 0.01;
    fPxSmear   = 0.0;
    fPySmear   = 0.0;
  }

  void TrackSmearMomentumPercent::SetMomentumSmear(Double_t px, Double_t py, Double_t pz) {
    fSmearMode = ESmearMode::kPxPyPz;
    fPxSmear   = px * 0.01;
    fPySmear   = py * 0.01;
    fPzSmear   = pz * 0.01;
    fPtSmear   = 0.0;
  }

  Package* TrackSmearMomentumPercent::Report() const {
    Package* pack = TrackSmear::Report();
    pack->AddObject(new ParameterString("Smear mode", fSmearMode == ESmearMode::kPtPz ? "PtPz" : "PxPyPz"));
    pack->AddObject(new ParameterDouble("Smear of px (%)", fPtSmear * 100.0));
    pack->AddObject(new ParameterDouble("Smear of py (%)", fPxSmear * 100.0));
    pack->AddObject(new ParameterDouble("Smear of pz (%)", fPySmear * 100.0));
    pack->AddObject(new ParameterDouble("Smear of pt (%)", fPtSmear * 100.0));
    return pack;
  }

  void TrackSmearMomentumPercent::ModifyTrack(ComplexTrack* mod) {
    const auto* mc = mod->GetImgTrack();
    if (!mc) return;
    const auto& mom   = mc->GetMomentum();
    Double_t px       = mom.Px();
    Double_t py       = mom.Py();
    Double_t pz       = mom.Pz();
    const Double_t m2 = mom.M2();
    switch (fSmearMode) {
      case ESmearMode::kPtPz: {
        const double scale = 1.0 + gRandom->Gaus(0, fPtSmear);
        px *= scale;
        py *= scale;
      } break;
      case ESmearMode::kPxPyPz: {
        px *= 1.0 + gRandom->Gaus(0, fPxSmear);
        py *= 1.0 + gRandom->Gaus(0, fPySmear);
      } break;
    }
    pz *= 1.0 + gRandom->Gaus(0, fPzSmear);
    const double e = TMath::Sqrt(m2 + px * px + py * py + pz * pz);
    mod->SetMomentum(px, py, pz, e);
    mod->GetRealTrack()->SetMomentum(px, py, pz, e);
  }

  Task::EInitFlag TrackSmearMomentumPercent::Init() { return Task::EInitFlag::kSUCCESS; }

  TrackSmearMomentumPercent::TrackSmearMomentumPercent(const TrackSmearMomentumPercent& obj) :
    TrackSmear(obj),
    fPxSmear(obj.fPxSmear),
    fPySmear(obj.fPySmear),
    fPzSmear(obj.fPzSmear),
    fPtSmear(obj.fPtSmear),
    fSmearMode(obj.fSmearMode) {}

  TrackSmearMomentumPercent::~TrackSmearMomentumPercent() {
    // TODO Auto-generated destructor stub
  }
}  // namespace Hal
