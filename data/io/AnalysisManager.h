/*
 * RunAna.h
 *
 *  Created on: 4 maj 2022
 *      Author: Daniel Wielanek
 *		E-mail: daniel.wielanek@gmail.com
 *		Warsaw University of Technology, Faculty of Physics
 */
#ifndef HAL_ANALYSIS_BASE_HALRUNANA_H_
#define HAL_ANALYSIS_BASE_HALRUNANA_H_

#include <TObject.h>
#include <TStopwatch.h>
#include <TString.h>

#include <atomic>
#include <csignal>

/**
 * represents analysis manager for data processing
 */
namespace Hal {
  class IOManager;
  class Source;
  class Task;
  class MagField;
  class Reader;
  class TriggerTask;
  class Package;
  class AnalysisManager : public TObject {
    static std::atomic<bool> fStopFlag;
    TStopwatch fTimer;
    Double_t fInitTime      = {0};
    Double_t fFinishTime    = {0};
    UInt_t fProcessedEvents = {0};
    Bool_t fTriggersEnabled = {kFALSE};
    Bool_t fProgressBar     = {kFALSE};
    Bool_t fFixRoot         = {kFALSE};
    MagField* fField        = {nullptr};
    Source* fSource         = {nullptr};
    TString fOutputFile;
    TString fOutTreeName = {"HalTree"};
    IOManager* fManager  = {nullptr};
    std::vector<TriggerTask*> fTriggers;
    std::vector<TriggerTask*> fActiveTriggers;
    std::vector<TriggerTask*> fPassiveTriggers;
    std::vector<Task*> fTasks;
    std::vector<Task*> fActiveTasks;
    std::vector<Task*> fPassiveTasks;
    void Finish();
    Bool_t DoStep(Int_t entry);
    static void HandleSignal(int signal);

  public:
    AnalysisManager();
    /**
     * enables progress bar
     */
    void EnableProgressBar() { fProgressBar = kTRUE; }
    /**
     * add task to analysis
     * @param ana
     */
    void AddTask(Task* ana);
    /**
     * initalize run
     */
    virtual Bool_t Init();
    /**
     * set name of the tree in output file
     * @param name
     */
    void SetOutTreeName(TString name) { fOutTreeName = name; }
    /**
     * process events from start to end -1
     * @param start
     * @param end
     * if both parameters equal -1 then process entire file
     */
    void Run(Int_t start = -1, Int_t end = -1);
    /**
     * set source with data
     * @param source
     */
    void SetSource(Source* source) { fSource = source; };
    /**
     * set name of the output file
     * @param name
     */
    void SetOutput(TString name) { fOutputFile = name; };
    /**
     * set magnetic field
     * @return
     */
    MagField* GetField() const { return fField; }
    /**
     * get magnetic field
     * @param field
     */
    void SetField(MagField* field) { fField = field; }
    /** skip saving name of output macro - this is ROOT bug that should be fixed soon*/
    void FixRoot() { fFixRoot = kTRUE; }
    AnalysisManager operator=(const AnalysisManager& other) = delete;
    virtual ~AnalysisManager();
    ClassDef(AnalysisManager, 1)
  };
}  // namespace Hal

#endif /* HAL_ANALYSIS_BASE_HALRUNANA_H_ */
