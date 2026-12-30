/*
 * TrackColDumAna.cxx
 *
 *  Created on: 12 sie 2022
 *      Author: Daniel Wielanek
 *		E-mail: daniel.wielanek@gmail.com
 *		Warsaw University of Technology, Faculty of Physics
 */

#include "TrackColDumAna.h"

#include "CompressionMap.h"
#include "CutCollection.h"
#include "CutContainer.h"
#include "DataManager.h"
#include "Event.h"
#include "MemoryMapManager.h"

#include <RtypesCore.h>

namespace Hal {

  TrackColDumAna::TrackColDumAna() {
    // TODO Auto-generated constructor stub
  }

  TrackColDumAna::~TrackColDumAna() {}

  TrackColDumAna::TrackColDumAna(const TrackColDumAna& other) : TrackAna(other) {}

  Task::EInitFlag TrackColDumAna::Init() {
    Task::EInitFlag flag = TrackAna::Init();
    if (flag != Task::EInitFlag::kSUCCESS) return flag;
    Int_t event_col = fCutContainer->GetEventCollectionsNo();
    if (event_col != 1) return Task::EInitFlag::kFATAL;
    // fSelectionMap.resize(fCutContainer->GetTrackCollectionsNo());
    // fBufferSize.resize(fCutContainer->GetTrackCollectionsNo());
    fCurrentEvent          = fMemoryMap->GetRawPointerToEvent();
    fNewEvent              = fCurrentEvent->GetNewEvent();
    DataManager* ioManager = DataManager::Instance();
    ioManager->Register(Form("%s.", fNewEvent->ClassName()), "HalEvents", fNewEvent, kTRUE);
    return flag;
  }

  void TrackColDumAna::ProcessEvent() {
    const int nTracks = fCurrentEvent->GetTotalTrackNo();
    fStatuses.resize(nTracks);
    fMap.Reset(nTracks);

    auto* cont = fCutContainer->GetEventCollection(fCurrentEventCollectionID);

    for (fTrackIndex = 0; fTrackIndex < nTracks; ++fTrackIndex) {
      fCurrentTrack          = fCurrentEvent->GetTrack(fTrackIndex);
      fStatuses[fTrackIndex] = fCurrentTrack->GetStatus();
      for (int j = 0; j < cont->GetNextNo(); ++j) {
        fCurrentTrackCollectionID = cont->GetNextAddr(j);
        if (fCutContainer->PassTrack(fCurrentTrack, fCurrentTrackCollectionID)) {
          fMap.MarkAsGood(fTrackIndex);
          fStatuses[fTrackIndex] += 1000 * fCurrentTrackCollectionID;
        }
      }
    }

    fMap.Recalculate();
    fNewEvent->Build(fCurrentEvent, fMap);

    for (int i = 0; i < fMap.GetNewSize(); ++i) {
      fNewEvent->GetTrack(i)->SetStatus(fStatuses[fMap.GetOldIndex(i)]);
    }
  }

  void TrackColDumAna::Exec(Option_t* option) {
    ++fProcessedEvents;
    fCurrentEvent             = fMemoryMap->GetTemporaryEvent();
    fCurrentEventCollectionID = 0;

    if (fCutContainer->PassEvent(fCurrentEvent, 0)) {
      ProcessEvent();
    } else {
      fMap.Reset(fCurrentEvent->GetTotalTrackNo());
      fMap.Recalculate();
      fNewEvent->Build(fCurrentEvent, fMap);
    }
  }

} /* namespace Hal */
