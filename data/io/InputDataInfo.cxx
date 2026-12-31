/*
 * ChainBuilder.cxx
 *
 *  Created on: 19 cze 2024
 *      Author: daniel
 */

#include "InputDataInfo.h"

#include <TChain.h>
#include <TCollection.h>
#include <TDirectoryFile.h>
#include <TFile.h>
#include <TKey.h>
#include <TList.h>
#include <TNamed.h>
#include <TSystem.h>
#include <TTree.h>
#include <fstream>
#include <initializer_list>
#include <iostream>

#include "Const.h"
#include "Cout.h"
#include "JobQueue.h"
#include "Std.h"
#include "StdString.h"
#include "XMLNode.h"

namespace Hal {


  InputDataInfo::InputDataInfo(TString file) : fListName(file) {
    if (file.EndsWith(".list")) {  // list file
      auto vec = Hal::Std::String::GetLinesFromFile(file, kTRUE);
      fFileNames.push_back(vec);
    } else if (file.EndsWith(".xml")) {  // xml file
      XMLFile xmlFile(file);
      auto& root  = xmlFile.GetRootNode();
      auto& files = root.GetChild("files");
      for (int i = 0; i < (int) files.GetNChildren(); i++) {
        auto& list = files.GetChild(i);
        fFileNames.push_back(std::vector<TString>());
        for (int j = 0; j < list.GetNChildren(); j++) {
          fFileNames[i].push_back(list.GetChild(j).GetValue());
        }
      }
    } else if (file.EndsWith("/")) {  // directory
      fFileNames.push_back(Hal::Std::Core::GetListOfFiles(file, "root", kTRUE, kTRUE));
    } else if (file.Length() == 0) {
      fFileNames.resize(1);
    } else {
      fFileNames.resize(1);
      fFileNames[0].push_back(file);
    }
  }

  InputDataInfo::InputDataInfo(std::initializer_list<TString> fileLists) {
    fListName = Form("initializer_list");
    for (auto file : fileLists) {
      fFileNames.push_back(Hal::Std::String::GetLinesFromFile(file, kTRUE));
    }
  }

  InputDataInfo::InputDataInfo(std::vector<std::vector<TString>> files) {
    fListName  = Form("2d vector");
    fFileNames = files;
  }

  TString InputDataInfo::GetSafeFile(Int_t level, Int_t entry) const {
    if (level < -1 || entry < 0) return "";
    const int idx = level + 1;
    if (idx >= static_cast<int>(fFileNames.size())) return "";
    if (entry >= static_cast<int>(fFileNames[idx].size())) return "";
    return fFileNames[idx][entry];
  }

  std::vector<TString> InputDataInfo::GetSafeFiles(Int_t level) const {
    if (level < -1) return {};
    const int idx = level + 1;
    if (idx >= static_cast<int>(fFileNames.size())) return {};
    return fFileNames[idx];
  }

  void InputDataInfo::AddFile(TString file) { AddFriend(file, -1); }

  void InputDataInfo::AddFriend(TString file, Int_t level) {
    if (level < -1) return;
    if ((int) fFileNames.size() < level + 2) { fFileNames.resize(level + 2); }
    fFileNames[level + 1].push_back(file);
  }

  Int_t InputDataInfo::GetNFiles() const {
    if (fFileNames.size() == 0) return -1;
    return fFileNames[0].size();
  }

  Int_t InputDataInfo::GetFriendsLevel() const { return fFileNames.size() - 1; }

  TString InputRootDataInfo::GetChainName(TString file) const {
    TFile* ftemp = new TFile(file);
    auto list    = (TList*) ftemp->GetListOfKeys();
    for (int i = 0; i < list->GetEntries(); i++) {
      TString keyName = ((TKey*) list->At(i))->GetName();
      auto tree       = dynamic_cast<TTree*>(ftemp->Get(keyName));
      if (tree) {
        ftemp->Close();
        delete ftemp;
        return keyName;
      }
    }
    ftemp->Close();
    delete ftemp;
    return "";
  }

  void InputRootDataInfo::GuessTrees() {
    fTreeNames.resize(fFileNames.size());
    for (size_t i = 0; i < fFileNames.size(); i++) {
      // Preserve user-defined tree names
      if (!fTreeNames[i].IsNull()) continue;
      const auto& list = fFileNames[i];
      if (list.empty()) continue;
      if (Hal::Std::Core::FileExists(list[0])) {
        fTreeNames[i] = GetChainName(list[0]);
      } else {
        Hal::Cout::PrintInfo(Form("Can't find tree in %s", list[0].Data()), EInfo::kDebugInfo);
      }
    }
  }

  InputRootDataInfo::InputRootDataInfo(TString file, TString treename) : InputDataInfo(file) {
    if (treename.Length() != 0) {
      fTreeNames.push_back(treename);
      return;
    }
    if (file.EndsWith(".xml")) {
      XMLFile xmlFile(file);
      auto& root      = xmlFile.GetRootNode();
      auto& treenames = root["treenames"];
      if (treenames) {
        for (int i = 0; i < treenames.GetNChildren(); i++) {
          fTreeNames.push_back(treenames.GetChild(i).GetValue());
        }
      }
      auto& files = root["files"];
      if (files) {
        for (int i = 0; i < files.GetNChildren(); i++) {
          auto vec = Hal::Std::String::ExplodeString(files.GetChild(i).GetValue(), ' ', false);
          fFileNames.push_back(vec);
        }
      }
    }
    // no file added pass via job ids
    if (file.Length() == 0) {
      Hal::Cout::PrintInfo("InputRootDataInfo: Taking file list from job DB", EInfo::kDebugInfo);
      TString var = Hal::JobQueue::GetDatasetPath();
      if (var.Length() == 0) {
        Hal::Cout::PrintInfo("InputRootDataInfo: Cannot find file list in job DB", EInfo::kWarning);
        return;
      }

      fListName             = "Job DB";
      const Int_t jobId     = Hal::JobQueue::GetJobId();
      const Int_t totalJobs = Hal::JobQueue::GetTotalJobs();
      if (jobId < 0 || totalJobs <= 0) return;
      std::ifstream datafile(var);
      if (!datafile.is_open()) {
        Hal::Cout::PrintInfo("InputRootDataInfo: Cannot open dataset file", EInfo::kError);
        return;
      }
      int fileLines = -1;  // first line is metadata
      std::string line;
      while (std::getline(datafile, line))
        ++fileLines;
      if (fileLines <= 0) return;

      datafile.clear();
      datafile.seekg(0, std::ios::beg);

      const int filesToProcess = TMath::Ceil(static_cast<double>(fileLines) / totalJobs);

      const int firstFile = filesToProcess * jobId;

      // Read tree names
      std::getline(datafile, line);

      auto trees = Hal::Std::String::ExplodeString(line, ' ', false);

      for (unsigned int i = 1; i < trees.size(); i++) {
        fTreeNames.push_back(trees[i]);
      }

      // Prepare main chain and friend chains
      const int levels = fTreeNames.empty() ? 1 : fTreeNames.size();

      fFileNames.clear();
      fFileNames.resize(levels);

      // Skip files assigned to previous jobs
      for (int i = 0; i < firstFile; i++) {
        if (!std::getline(datafile, line)) return;
      }

      // Load files assigned to current job
      int loadedFiles = 0;

      while (loadedFiles < filesToProcess && std::getline(datafile, line)) {
        if (levels == 1) {
          fFileNames[0].push_back(line);
        } else {
          auto files = Hal::Std::String::ExplodeString(line, ' ', false);
          if (files.size() != static_cast<size_t>(levels)) {
            Hal::Cout::PrintInfo("InputRootDataInfo: Invalid dataset entry", EInfo::kError);
            fFileNames.clear();
            return;
          }
          for (int i = 0; i < levels; i++) {
            fFileNames[i].push_back(files[i]);
          }
        }
        loadedFiles++;
      }
    }
  }

  InputRootDataInfo::InputRootDataInfo(std::initializer_list<TString> fileLists, std::initializer_list<TString> treeNames) :
    InputDataInfo(fileLists) {
    if (treeNames.size() != 0) { fTreeNames = Hal::Std::Core::GetVector(treeNames); }
  }

  InputRootDataInfo::InputRootDataInfo(std::vector<std::vector<TString>> files) : InputDataInfo(files) {}

  TChain* InputRootDataInfo::GetChain() {
    if (fChain) return fChain;
    if (fFileNames.empty()) return nullptr;
    GuessTrees();
    for (size_t i = 0; i < fFileNames.size(); i++) {
      if (fFileNames[i].empty() || fTreeNames[i].IsNull()) {
        Hal::Cout::PrintInfo(Form("Invalid input tree at level %i", (int) i), EInfo::kError);
        return nullptr;
      }
    }
    fChain = new TChain(fTreeNames[0]);
    for (auto name : fFileNames[0])
      fChain->AddFile(name);
    int entries = fChain->GetEntries();
    for (unsigned int i = 1; i < fFileNames.size(); i++) {
      TChain* minichain = new TChain(fTreeNames[i]);
      for (auto friendName : fFileNames[i])
        minichain->AddFile(friendName);
      fChain->AddFriend(minichain);
      if (minichain->GetEntries() != entries) {
        Hal::Cout::PrintInfo("Warning different number of entries detected in ChainBuilder", Hal::EInfo::kError);
      }
    }
    return fChain;
  }

  void InputDataInfo::Print(Option_t* /* option*/) const {
    std::vector<TString> header;
    header.push_back("No");
    header.push_back("Main file");
    for (int i = 1; i < (int) fFileNames.size(); i++) {
      header.push_back(Form("Friend_%i", i - 1));
    }
    Hal::Cout::SetLineLenght(26 * header.size());
    Hal::Cout::Database(header);
    for (int pos = 0; pos < (int) fFileNames[0].size(); pos++) {
      std::vector<TString> str;
      str.push_back(Form("%i", pos));
      for (int level = 0; level < (int) fFileNames.size(); level++) {
        if ((int) fFileNames[level].size() > pos) {
          TString path = fFileNames[level][pos];
          if (path.Length() > 25) {
            int crop = path.Length() - 25;
            path     = TString(path(crop, path.Length()));
            path     = Form("..%s", path.Data());
          }
          str.push_back(path);
        } else {
          str.push_back(" ");
        }
      }
      Hal::Cout::Database(str);
    }
    Hal::Cout::SetLineLenght(100);
  }

  void InputRootDataInfo::Print(Option_t* /*option*/) const {
    std::vector<TString> header;
    header.push_back("No");
    header.push_back("Main file");
    for (int i = 1; i < (int) fFileNames.size(); i++) {
      header.push_back(Form("Friend_%i", i - 1));
    }
    Hal::Cout::SetLineLenght(26 * header.size());
    Hal::Cout::Database(header);
    std::vector<TString> line;
    line.push_back("Tree names:");
    for (auto tree : fTreeNames) {
      line.push_back(tree);
    }
    Hal::Cout::Database(line);
    for (int pos = 0; pos < (int) fFileNames[0].size(); pos++) {
      std::vector<TString> str;
      str.push_back(Form("%i", pos));
      for (int level = 0; level < (int) fFileNames.size(); level++) {
        if ((int) fFileNames[level].size() > pos) {
          TString path = fFileNames[level][pos];
          if (path.Length() > 25) {
            int crop = path.Length() - 25;
            path     = TString(path(crop, path.Length()));
            path     = Form("..%s", path.Data());
          }
          str.push_back(path);
        } else {
          str.push_back(" ");
        }
      }
      Hal::Cout::Database(str);
    }
    Hal::Cout::SetLineLenght(100);
  }

} /* namespace Hal */
