/*
 * TrackClonesTemplate.cxx
 *
 *  Created on: 12 lip 2019
 *      Author: Daniel Wielanek
 *		E-mail: daniel.wielanek@gmail.com
 *		Warsaw University of Technology, Faculty of Physics
 */

#include "TrackClones.h"

#include "Cout.h"
#include "DataManager.h"
#include "IOManager.h"

namespace Hal {
  TrackClones::TrackClones(TString className, TString branchname, TString dirname) :
    fBranchName(branchname), fDirName(dirname), fClones(NULL) {
    if (className != "") {
      fOwnClones = kTRUE;
      fClones    = new TClonesArray(className);
    }
  }

  void TrackClones::Register(Bool_t write) {
    DataManager* mngr = DataManager::Instance();
    mngr->Register(fBranchName, fDirName, fClones, write);
  }

  void TrackClones::GetFromTree() {
    if (fClones) { delete fClones; }
    fClones    = NULL;
    fClones    = (TClonesArray*) DataManager::Instance()->GetObject(fBranchName);
    fOwnClones = false;
    if (fClones == NULL) { Cout::PrintInfo(Form("Branch %s not found!", fBranchName.Data()), EInfo::kError); }
  }

  TrackClones::~TrackClones() {
    if (fClones && fOwnClones) delete fClones;
  }

  Bool_t TrackClones::ExistInTree() const {
    DataManager* mngr = DataManager::Instance();
    return mngr->CheckBranch(fBranchName);
  }

  void TrackClones::Compress(Int_t* map, Int_t /*map_size*/) {
    Int_t good_pos = 0;
    for (int i = 0; i < fClones->GetEntriesFast(); i++) {
      if (i == map[good_pos]) {
        good_pos++;
        continue;
      }
      fClones->RemoveAt(i);
    }
    fClones->Compress();
  }

  void TrackClones::DeleteClones() {
    if (fClones) delete fClones;
    fClones = NULL;
  }
}  // namespace Hal
