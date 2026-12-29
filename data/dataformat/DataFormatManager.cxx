/*
 * DataFormatManager.cxx
 *
 *  Created on: 23-06-2014
 *      Author: Daniel Wielanek
 *		E-mail: daniel.wielanek@gmail.com
 *		Warsaw University of Technology, Faculty of Physics
 */

#include "DataFormatManager.h"

#include "Cout.h"
#include "DataManager.h"
#include "Event.h"

#include <TList.h>
#include <TObjArray.h>
#include <TObjString.h>
#include <TString.h>

#include <unordered_set>
#include <vector>

namespace Hal {
  DataFormatManager* DataFormatManager::fgInstance = NULL;

  DataFormatManager::DataFormatManager() : fDataFormatBuffered(), fDataFormatNonBuffered() {
    if (fgInstance) {
      Cout::PrintInfo("Singleton of DataFormatManager already exist, don't use constructor of DataFormatManager",
                      EInfo::kLowWarning);
      return;
    } else {
      fgInstance = this;
    }
  }

  Event* DataFormatManager::GetNewEvent(Int_t task_id, EFormatDepth format_depth) const {
    if (format_depth == EFormatDepth::kBuffered) { return fDataFormatBuffered[task_id]->GetNewEvent(); }
    return fDataFormatNonBuffered[task_id]->GetNewEvent();
  }

  Track* DataFormatManager::GetNewTrack(Int_t task_id, EFormatDepth format_depth) const {
    if (format_depth == EFormatDepth::kBuffered) { return fDataFormatBuffered[task_id]->GetNewTrack(); }
    return fDataFormatNonBuffered[task_id]->GetNewTrack();
  }

  void DataFormatManager::SetFormat(Event* format, Int_t task_id, EFormatDepth depth, Bool_t silent) {
    if (task_id < 0 || task_id >= static_cast<Int_t>(fDataFormatBuffered.size())) {
      Cout::PrintInfo("Invalid task id", EInfo::kCriticalError);
      return;
    }
    if (!format) return;
    auto set = [&](Event*& ptr, Event* newFormat) {
      if (ptr && ptr != newFormat && !silent) Cout::PrintInfo("Overwriting format", EInfo::kLowWarning);

      ptr = newFormat;
    };

    switch (depth) {
      case EFormatDepth::kBuffered: {
        set(fDataFormatBuffered[task_id], format);
      } break;
      case EFormatDepth::kNonBuffered: {
        set(fDataFormatNonBuffered[task_id], format);
      } break;
      case EFormatDepth::kAll: {
        set(fDataFormatBuffered[task_id], format);
        set(fDataFormatNonBuffered[task_id], format);
      } break;
    };
  }

  DataFormatManager* DataFormatManager::Instance() {
    if (!fgInstance) { fgInstance = new DataFormatManager(); }
    return fgInstance;
  }

  TString DataFormatManager::GetFormatName(Int_t task_id, EFormatDepth format_depth) const {
    if (format_depth == EFormatDepth::kBuffered) { return fDataFormatBuffered[task_id]->GetFormatName(); }
    return fDataFormatNonBuffered[task_id]->GetFormatName();
  }

  Event* DataFormatManager::FindReaderFormat() {
    DataManager* datamanager = DataManager::Instance();
    auto event               = dynamic_cast<Hal::Event*>(datamanager->GetObject(Hal::Const::DefaultBranchName()));
    if (event) return event;
    auto branchList = datamanager->GetBranchNameList();
    for (auto branch : branchList) {
      TObject* temp = datamanager->GetObject(branch);
      if (dynamic_cast<Hal::Event*>(temp)) { event = (Hal::Event*) temp; }
    }
    return event;
  }

  void DataFormatManager::Reset() {
    std::unordered_set<Event*> formats(fDataFormatBuffered.begin(), fDataFormatBuffered.end());
    formats.insert(fDataFormatNonBuffered.begin(), fDataFormatNonBuffered.end());
    fDataFormatBuffered.clear();
    fDataFormatNonBuffered.clear();
    for (auto event : formats)
      delete event;
  }

  DataFormatManager::~DataFormatManager() {
    Reset();
    if (fgInstance == this) fgInstance = nullptr;
  }

  Bool_t DataFormatManager::FormatExist(Int_t task_id, EFormatDepth format_depth) const {
    return GetFormat(task_id, format_depth) != nullptr;
  }

  Int_t DataFormatManager::RegisterFormat() {
    const Int_t id = fDataFormatBuffered.size();
    fDataFormatBuffered.push_back(nullptr);
    fDataFormatNonBuffered.push_back(nullptr);
    return id;
  }

  const Event* DataFormatManager::GetFormat(Int_t task_id, EFormatDepth format_depth) const {
    if (task_id < 0 || task_id >= static_cast<Int_t>(fDataFormatBuffered.size())) return nullptr;
    if (format_depth == EFormatDepth::kBuffered) {
      return fDataFormatBuffered[task_id];
    }
    return fDataFormatNonBuffered[task_id];
  }
}  // namespace Hal
