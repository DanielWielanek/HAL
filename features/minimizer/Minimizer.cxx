/*
 * HalMinimizer.cxx
 *
 *  Created on: 7 lis 2019
 *      Author: Daniel Wielanek
 *		E-mail: daniel.wielanek@gmail.com
 *		Warsaw University of Technology, Faculty of Physics
 */

#include "Minimizer.h"

#include <Math/IFunction.h>
#include <Math/IFunctionfwd.h>
#include <Rtypes.h>
#include <RtypesCore.h>
#include <TDecompChol.h>
#include <TMath.h>
#include <TMathBase.h>
#include <TString.h>
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <iostream>
#include <limits>
#include <map>
#include <string>
#include <vector>

#include "Cout.h"
#include "MultiDimDataManager.h"
#include "MultiDimFile.h"
#include "Std.h"
#include "StdMath.h"

namespace Hal {
  Minimizer* Minimizer::fgInstance = NULL;
  Minimizer::Minimizer() :
    fFunc(nullptr),
    fMinimizeType(kScan),
    fNCalls(0),
    fDiscreteFit(kFALSE),
    fTrace(kFALSE),
    fMapSet(kFALSE),
    fGlobMin(1.),
    fNDF(0),
    fQuantumFits(nullptr),
    fSmoothFits(nullptr),
    fErrors(nullptr),
    fTempParams(nullptr) {}

  // set param methods

  bool Minimizer::SetFixedVariable(unsigned int ivar, const std::string& name, double val) {
    if (fParameters.size() <= ivar) { fParameters.resize(ivar + 1); }
    fParameters[ivar].SetParName(name);
    fParameters[ivar].SetRange(val, val);
    fParameters[ivar].SetIsFixed(kTRUE);
    return true;
  }

  bool Minimizer::SetVariableLimits(unsigned int ivar, double lower, double upper) {
    if (lower > upper) {
      double temp = upper;
      upper       = lower;
      lower       = temp;
    }
    if (fParameters.size() <= ivar) { fParameters.resize(ivar + 1); }
    fParameters[ivar].SetRange(lower, upper);
    fParameters[ivar].SetIsFixed(kFALSE);
    return true;
  }

  bool
  Minimizer::SetLimitedVariable(unsigned int ivar, const std::string& name, double val, double step, double lower, double upper) {
    if (fParameters.size() <= ivar) { fParameters.resize(ivar + 1); }
    fParameters[ivar].SetParName(name);
    fParameters[ivar].SetRange(lower, upper);
    fParameters[ivar].SetStartVal(val);
    if (!IsMapSet()) fParameters[ivar].SetMapRange(lower, upper, TMath::Nint((upper - lower) / step + 1));
    fParameters[ivar].SetIsFixed(kFALSE);
    return true;
  }

  // recalc methods

  void Minimizer::InitFit() {
    fNonConstMap.clear();
    fAllowedValues.clear();
    fStateVector.resize(GetNParams());
    fStateVectorMin.resize(GetNParams());
    for (auto& x : fStateVector)
      x = 0;
    for (auto& x : fStateVectorMin)
      x = 0;
    fNCalls   = 0;
    fFreePars = 0;
    for (unsigned int i = 0; i < fParameters.size(); i++) {
      if (!fParameters[i].IsFixed()) {
        fNonConstMap.push_back(i);
        fFreePars++;
      }
    }
    auto lambda = [](Int_t a, Int_t b) -> bool { return a < b; };
    std::sort(fNonConstMap.begin(), fNonConstMap.end(), lambda);
    Cout::PrintInfo("BEFORE INIT ", EInfo::kLowWarning);
    std::cout << Cout::GetColor(kBlue);
    Cout::Database({"ParName", "MinMap", "MaxMap", "Points", "Step", "Min", "Max"});
    std::cout << Cout::GetDisableColor();
    for (unsigned int i = 0; i < fParameters.size(); i++) {
      if (fParameters[i].IsFixed()) { std::cout << Cout::GetColor(kOrange); }
      Cout::Database({fParameters[i].GetParName().Data(),
                      Form("%4.4f", fParameters[i].GetMapMin()),
                      Form("%4.4f", fParameters[i].GetMapMax()),
                      Form("%d", fParameters[i].GetNPoints()),
                      Form("%4.4f", fParameters[i].GetStepSize()),
                      Form("%4.4f", fParameters[i].GetMin()),
                      Form("%4.4f", fParameters[i].GetMax())});
      if (fParameters[i].IsFixed()) std::cout << Cout::GetDisableColor();
    }

    // round minimum
    for (unsigned int i = 0; i < fParameters.size(); i++) {
      fParameters[i].SetIsDiscrete(kTRUE);  // all parameters must be discrete
      fParameters[i].Init();
      // fParameters[i].Print();
    }
    Cout::PrintInfo("AFTER INIT ", EInfo::kLowWarning);
    std::cout << Cout::GetColor(kBlue);
    Cout::Database({"ParName", "MinMap", "MaxMap", "Points", "Step", "Min", "Max"});
    std::cout << Cout::GetDisableColor();
    for (unsigned int i = 0; i < fParameters.size(); i++) {
      if (fParameters[i].IsFixed()) { std::cout << Cout::GetColor(kOrange); }
      Cout::Database({fParameters[i].GetParName().Data(),
                      Form("%4.4f", fParameters[i].GetMapMin()),
                      Form("%4.4f", fParameters[i].GetMapMax()),
                      Form("%d", fParameters[i].GetNPoints()),
                      Form("%4.4f", fParameters[i].GetStepSize()),
                      Form("%4.4f", fParameters[i].GetMin()),
                      Form("%4.4f", fParameters[i].GetMax())});
      if (fParameters[i].IsFixed()) std::cout << Cout::GetDisableColor();
    }
    if (fQuantumFits) {
      delete[] fQuantumFits;
      delete[] fSmoothFits;
      delete[] fErrors;
      delete[] fTempParams;
    }
    fQuantumFits = new double[GetNParams()];
    fSmoothFits  = new double[GetNParams()];
    fErrors      = new double[GetNParams()];
    fParamsMin.resize(GetNParams());
    fTempParams = new double[GetNParams()];
    for (int i = 0; i < GetNParams(); i++) {
      if (fParameters[i].IsFixed()) { fTempParams[i] = fParameters[i].GetStartVal(); }
    }
    fGlobMin = DBL_MAX;
    for (int i = 0; i < GetNParams(); i++) {
      fAllowedValues.push_back(fParameters[i].GetValuesArray());
    }
  }

  void Minimizer::Reset() {
    fParameters.clear();
    if (fMapSet) {
      Hal::Cout::PrintInfo("Hal::Minimizer Reset", EInfo::kLowWarning);
      fMapSet = kFALSE;
    }
  }


  // minimize methods


  bool Minimizer::Minimize() {
    if (GetNParams() == 0) return false;
    InitFit();
    PrepareDump();
    switch (fMinimizeType) {
      case eMinimizeType::kAnt: {
        /*    LoopOverParameter(0);
            for (unsigned int i = 0; i < GetNParams(); i++) {
              fTempParams[i] = fParamsMin[i];
              fSmoothFits[i] = fParamsMin[i];
            }
            std::cout << "*************************" << std::endl;
            EstimateErrors();
            FinishFit();*/
        std::cout << "Ant Minimiser" << std::endl;
        MinimizeAnt();
      } break;
      case eMinimizeType::kScan: {
        // MinimizeAnt();
        std::cout << "Scan minimizer" << std::endl;
        MinimizeScan();
      } break;
      case eMinimizeType::kNedlerMead: {
        MinimizeNelderMead();
      }
    }
    FinishFit();
    if (fDumpFile) {
      delete fDumpFile;
      fDumpFile = nullptr;
    }
    return true;
  }

  const double* Minimizer::X() const {
    if (!fDiscreteFit) return fSmoothFits;
    return fQuantumFits;
  }

  void Minimizer::SetFunction(const ROOT::Math::IMultiGenFunction& func) {
    fFunc = const_cast<ROOT::Math::IMultiGenFunction*>(&func);
  }

  void Minimizer::SetParamConf(const MinimizerStepConf& conf, Bool_t overwrite) {
    conf.SetParameters(fParameters, overwrite);
    fMapSet = kTRUE;
  }

  Minimizer::~Minimizer() {
    if (fQuantumFits) {
      delete[] fQuantumFits;
      delete[] fSmoothFits;
      delete[] fErrors;
      delete[] fTempParams;
    }
  }

  Bool_t Minimizer::LoopOverParameter(Int_t param) {
    /** all parameters set **/
    if ((UInt_t) param == fNonConstMap.size()) {
      Double_t chi = GetChi2();
      if (fDump) {
        for (int i = 0; i < (int) fParameters.size(); i++) {
          (*fDumpFile->GetValues())[i + 1] = fTempParams[i];
        }
        (*fDumpFile->GetValues())[0] = chi;
        fDumpFile->Fill();
      }
      if (chi < fGlobMin) {
        fGlobMin        = chi;
        fStateVectorMin = fStateVector;
      }
      return kTRUE;
    }
    /** make loop over other parameters **/
    Int_t pairID = fNonConstMap[param];
    for (unsigned int i = 0; i < fAllowedValues[pairID].size(); i++) {
      fStateVector[pairID] = i;
      Bool_t val           = LoopOverParameter(param + 1);
      if (val == kFALSE) return kFALSE;
    }
    return kTRUE;
  }

  void Minimizer::EstimateErrors() {
    for (int i = 0; i < GetNParams(); i++) {
      if (IsFixed(i)) {
        fQuantumFits[i] = fParamsMin[i];
        fSmoothFits[i]  = fParamsMin[i];
        fErrors[i]      = 0;
      } else {
        Double_t par, err, parQ;
        EstimateError(i, par, parQ, err);
        fQuantumFits[i] = parQ;
        fSmoothFits[i]  = par;
        fErrors[i]      = err;
      }
    }
  }

  void Minimizer::EstimateError(Int_t par, Double_t& min, Double_t& quantumMin, Double_t& error) {

    Double_t x2   = fParamsMin[par];
    Double_t step = fParameters[par].GetStepSize();
    Double_t x1   = x2 - step;
    Double_t x3   = x2 + step;
    Double_t y2   = fGlobMin / fNDF;
    Double_t y3, y1 = 0;
    if (fParameters[par].IsFixed()) {
      min        = x2;
      quantumMin = x2;
      error      = 0;
      return;
    }

    for (int i = 0; i < GetNParams(); i++)
      fTempParams[i] = fParamsMin[i];
    if (x1 >= fParameters[par].GetMapMin()) {
      fTempParams[par] = x1;
      y1               = (*fFunc)(fTempParams) / fNDF;
    }
    if (x3 > fParameters[par].GetMapMax()) {
      y3 = y1;
    } else {
      fTempParams[par] = x3;
      y3               = (*fFunc)(fTempParams) / fNDF;
    }
    if (x1 < fParameters[par].GetMapMin()) { y1 = y3; }
    fTempParams[par] = fParamsMin[par];
    Double_t a, b, c;
    Hal::Std::Math::FitParabola(x1, x2, x3, y1, y2, y3, a, b, c);
    // Double_t X1, X2;
    // Hal::Std::Math::SolveParabola(a, b, c - 0.9 * fGlobMin / fNDF, X1, X2);
    Double_t min_Fit = -b / (2.0 * a);


    //    std::cout << " pAR " << x1 << " " << x2 << " " << x3 << " " << y1 << " " << y2 << " " << y3 << " " << a << std::endl;

    quantumMin = fParamsMin[par];
    min        = min_Fit;
    // error      = TMath::Max(TMath::Abs(min_Fit - X1), TMath::Abs(min_Fit - X2));
    //  hessian-like method
    error = TMath::Sqrt(1.0 / (a * fNDF));
    return;
    /*
      // SolveEquation(x1, x2, x3, y1, y2, y3, par);
      Double_t C       = fDeriveratives[par][0];
      Double_t B       = fDeriveratives[par][1];
      Double_t A       = fDeriveratives[par][2];
      Double_t min_x   = -B / (2.0 * A);
      Double_t min_chi = min_x * B + min_x * min_x * A + C;
      min              = min_x;
      C                = C - min_chi * 1.1;
      // ten minimizer daje bledy o polowe mniejsze dlaczego?

       * przykladowo w pewnej analizie robilem skok o 1, mama chi2 znajduje minimum
       * na 4 ale jak to sie fituje parabola (jak robi to minimizer) to minimum jest
       * na 4.15 w efekcie najmniejsza wartoscia z paraboli jest 4.15 z dwoma
       * miejscami zerowymi np. 4 i 4.3 chi2 liczy odleglosc do min. w mapie i daje
       * 4 ten kod liczy odleglosc do min. w ficie parabolicznym i daje 4.15 w
       * efekcie rozrzut w przypadku 1 to 0.3 a w drugim to 0.15

      Double_t delta = TMath::Sqrt(B * B - 4. * A * C);
      Double_t xs    = (-B + delta) / (2. * A);
      error          = TMath::Abs(xs - min_x);*/
  }

  Bool_t Minimizer::IsFixed(Int_t i) const { return fParameters[i].IsFixed(); }

  Minimizer* Minimizer::Instance() {
    if (fgInstance == NULL) fgInstance = new Minimizer();
    //	fgInstance->Reset();
    return fgInstance;
  }

  void Minimizer::FinishFit() {
    for (int i = 0; i < GetNParams(); i++) {
      fParamsMin[i] = fAllowedValues[i][fStateVectorMin[i]];
    }
    if (fUseCov) {
      bool good = EstimateCovariance();
      if (!good) {
        std::cout << "Cannot use covariances" << std::endl;
        EstimateErrors();
      }
    } else {
      EstimateErrors();
    }
    delete[] fTempParams;
    fTempParams = nullptr;
  }

  void Minimizer::SetMinimizerType(TString opt) {
    opt.ToLower();
    if (opt == "scan") {
      fMinimizeType = kScan;
    } else if (opt == "ant") {
      fMinimizeType = kAnt;
    }
  }

  void Minimizer::MinimizeAnt() {
    const int freePars   = GetNFree();
    const int directions = 2 * freePars;
    int direction        = 0;
    int bad              = 0;
    fGlobMin             = GetChi2();
    fStateVectorMin      = fStateVector;
    if (freePars == 0) return;
    while (bad < directions && fNCalls < 1000000) {
      const int par    = fNonConstMap[direction % freePars];
      const int dir    = direction < freePars ? 1 : -1;
      const int oldBin = fStateVector[par];
      const int newBin = oldBin + dir;

      if (newBin < 0 || newBin >= (int) fAllowedValues[par].size()) {
        direction = (direction + 1) % directions;
        bad++;
        continue;
      }

      // try jump
      fStateVector[par] = newBin;

      const double chi = GetChi2();

      if (chi < fGlobMin) {
        // good jump keep going
        fGlobMin        = chi;
        fStateVectorMin = fStateVector;
        bad             = 0;
      } else {
        // bad jump, reverse
        fStateVector[par] = oldBin;
        direction         = (direction + 1) % directions;
        bad++;
      }
    }
    SetTempParams();
  }

  void Minimizer::MinimizeScan() {
    // set start parameters
    for (auto& x : fStateVector) {
      x = 0;
    }
    SetTempParams();
    for (unsigned int i = 0; i < fParameters.size(); i++) {
      fTempParams[i] = fParameters[i].GetMin();
    }
    LoopOverParameter(0);
    for (int i = 0; i < GetNParams(); i++) {
      fTempParams[i]  = fParamsMin[i];
      fSmoothFits[i]  = fParamsMin[i];
      fQuantumFits[i] = fParamsMin[i];
    }
  }
  /*
    void Minimizer::MinimizeNelderMead() {
      InitFit();
      // meat
      Hal::Array_2<Double_t> vertices;
      vertices.MakeBigger(fFreePars + 1, fFreePars);
      Hal::Array_1<Double_t> chiMap;
      chiMap.MakeBigger(fFreePars + 1);
      Hal::Array_1<Double_t> centroid, futurePar, worstPar;
      centroid.MakeBigger(fFreePars);
      futurePar.MakeBigger(fFreePars);
      worstPar.MakeBigger(fFreePars);
      for (int i = 0; i < fFreePars; i++) {
        for (int j = 0; j < fFreePars; j++) {
          vertices[i][j] = fParameters[fNonConstMap[i]].GetMin();
        }
      }
      for (int j = 0; j < fFreePars; j++) {
        vertices[fFreePars][j] = fParameters[fNonConstMap[0]].GetMax();
      }

      auto copyPars = [&](const Hal::Array_1<Double_t>& val) {
        for (int i = 0; i < fFreePars; i++){
          //    fTempParams[fNonConstMap[i]] = fParameters[i].FindClosest(val[i]);
        }
      };

      // calcualte first vertices
      for (int i = 0; i < fFreePars + 1; i++) {
        for (int j = 0; j < fFreePars; j++) {
          copyPars(vertices[i]);
        }
        chiMap[i] = (*fFunc)(fTempParams);
      }

      Bool_t found = kTRUE;
      while (found) {
        int largest_chi, lowest_chi;
        double max_chi = chiMap.FindMax(largest_chi);
        double min_chi = chiMap.FindMin(lowest_chi);
        // find worse vertice
        double almost_max_chi = 0;
        for (int i = 0; i < fFreePars + 1; i++) {
          if (chiMap[i] > almost_max_chi && chiMap[i] != max_chi) { almost_max_chi = chiMap[i]; }
        }
        worstPar = vertices[largest_chi];

        // double calc centroid

        for (int i = 0; i < fFreePars; i++) {
          centroid[i] = 0;
          for (int j = 0; j < fFreePars + 1; j++) {
            if (j == largest_chi) continue;
            centroid += vertices[i];
          }
          centroid = centroid / double(fFreePars);
        }
        // do reflection
        futurePar = centroid + (centroid - worstPar);
        copyPars(futurePar);
        double chi_r = (*fFunc)(fTempParams);

        if (chi_r < almost_max_chi && chi_r > min_chi) {
          vertices[largest_chi] = futurePar;
          continue;
        }
        if (chi_r <= min_chi) {  // expand
        }

        // double second_worst_chi = 0; //ntot used warning
        for (int i = 0; i < fFreePars; i++) {
          centroid[i] = 0;
          for (int j = 0; j < fFreePars + 1; j++) {
            if (j == largest_chi) continue;
            centroid += vertices[i];
            centroid += vertices[i];
          }
          centroid = centroid / double(fFreePars);
        }
      }

      futurePar = centroid + (centroid - worstPar);
      copyPars(futurePar);
      // double chi_r = (*fFunc)(fTempParams); not used warning
      // TO DO complete this https://codesachin.wordpress.com/2016/01/16/nelder-mead-optimization/

      EstimateErrors();
      FinishFit();
    }*/

  void Minimizer::MinimizeNelderMead() {

    // Pomijamy parametry ustalone oraz osie z jednym punktem.
    std::vector<int> active;

    for (int par : fNonConstMap) {
      if (fAllowedValues[par].size() > 1) active.push_back(par);
    }

    const int n = active.size();

    if (n == 0) {
      fGlobMin        = GetChi2();
      fStateVectorMin = fStateVector;
      return;
    }

    using Point = std::vector<double>;

    struct Vertex {
      Point pos;
      double chi;
    };

    const int maxCalls      = 1000000;
    const int maxIterations = 10000;
    const double infinity   = std::numeric_limits<double>::infinity();
    std::map<std::vector<int>, double> cache;

    // evalution of chi2 on grid

    auto evaluate = [&](Point pos) -> Vertex {
      std::vector<int> indexes(n);
      for (int i = 0; i < n; i++) {
        const int par  = active[i];
        const int size = fAllowedValues[par].size();
        pos[i]         = std::clamp(pos[i], 0.0, double(size - 1));
        indexes[i]     = std::lround(pos[i]);
      }
      auto found = cache.find(indexes);
      if (found != cache.end()) return {pos, found->second};
      if (fNCalls >= maxCalls) return {pos, infinity};
      for (int i = 0; i < n; i++) {
        fStateVector[active[i]] = indexes[i];
      }
      double chi = GetChi2();
      if (!std::isfinite(chi)) chi = infinity;
      cache.emplace(indexes, chi);
      if (chi < fGlobMin) {
        fGlobMin        = chi;
        fStateVectorMin = fStateVector;
      }
      return {pos, chi};
    };

    // staring point

    Point start(n);
    for (int i = 0; i < n; i++) {
      const int par      = active[i];
      const auto& values = fAllowedValues[par];
      const double val   = fParameters[par].GetStartVal();
      auto it =
        std::min_element(values.begin(), values.end(), [&](double a, double b) { return std::abs(a - val) < std::abs(b - val); });
      start[i] = it - values.begin();
    }

    // build first simplex

    std::vector<Vertex> simplex;
    simplex.push_back(evaluate(start));
    for (int i = 0; i < n; i++) {
      Point pos         = start;
      const double last = fAllowedValues[active[i]].size() - 1;
      const double step = std::max(1.0, std::round(last / 4.0));
      if (pos[i] < last / 2.0)
        pos[i] += step;
      else
        pos[i] -= step;
      simplex.push_back(evaluate(pos));
    }

    // main loop

    for (int iter = 0; iter < maxIterations && fNCalls < maxCalls; iter++) {
      // sort from best to worst
      std::sort(simplex.begin(), simplex.end(), [](const Vertex& a, const Vertex& b) { return a.chi < b.chi; });
      // check simplex size
      double diameter = 0;
      for (int i = 1; i <= n; i++) {
        for (int j = 0; j < n; j++) {
          diameter = std::max(diameter, std::abs(simplex[i].pos[j] - simplex[0].pos[j]));
        }
      }
      // simplex much smaller than grid step
      if (diameter < 0.25) break;
      // mass center without worst vertex
      Point centroid(n, 0.0);
      for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
          centroid[j] += simplex[i].pos[j];
        }
      }
      for (double& x : centroid)
        x /= n;
      // making new point
      auto trial = [&](double factor) {
        Point pos(n);
        for (int i = 0; i < n; i++) {
          pos[i] = centroid[i] + factor * (centroid[i] - simplex[n].pos[i]);
        }
        return evaluate(pos);
      };

      // 1. reflectoin

      Vertex reflected = trial(1.0);
      // 2. expansion.
      if (reflected.chi < simplex[0].chi) {
        Vertex expanded = trial(2.0);
        simplex[n]      = expanded.chi < reflected.chi ? expanded : reflected;
        continue;
      }
      // mirror is good enogh
      if (reflected.chi < simplex[n - 1].chi) {
        simplex[n] = reflected;
        continue;
      }

      // ========================================================
      // 3. contraction

      if (reflected.chi < simplex[n].chi) {
        // outer
        Vertex contracted = trial(0.5);
        if (contracted.chi <= reflected.chi) {
          simplex[n] = contracted;
          continue;
        }
      } else {
        // inner
        Vertex contracted = trial(-0.5);
        if (contracted.chi < simplex[n].chi) {
          simplex[n] = contracted;
          continue;
        }
      }
      // 4. Kurczenie całego simpleksu.

      const Point best = simplex[0].pos;
      for (int i = 1; i <= n; i++) {
        Point pos(n);
        for (int j = 0; j < n; j++) {
          pos[j] = best[j] + 0.5 * (simplex[i].pos[j] - best[j]);
        }
        simplex[i] = evaluate(pos);
      }
    }

    fStateVector = fStateVectorMin;
    SetTempParams();
  }

  void Minimizer::ChangeStateVector(std::vector<Int_t>& vec) { std::rotate(vec.begin(), vec.end() - 1, vec.end()); }

  bool Minimizer::SetParLimits(unsigned int ivar, double min, double max) {
    if (min > max) {
      double temp = max;
      max         = min;
      min         = temp;
    }
    fParameters[ivar].SetMin(min);
    fParameters[ivar].SetMax(max);
    return true;
  }

  void Minimizer::SetTempParams() {
    for (int i = 0; i < GetNParams(); i++) {
      fTempParams[i] = fAllowedValues[i][fStateVector[i]];
    }
  }

  Double_t Minimizer::GetChi2() {
    SetTempParams();
    fNCalls++;
    return (*fFunc)(fTempParams);
  }

  void Minimizer::SetDumpFile(TString dumpFile) {
    if (dumpFile.Length() == 0)
      fDump = kFALSE;
    else {
      fDump         = kTRUE;
      fDumpFileName = dumpFile;
    }
  }

  Bool_t Minimizer::EstimateCovariance() {

    const int n = GetNFree();
    fCovariance.ResizeTo(GetNParams(), GetNParams());
    fCovariance.Zero();
    if (n == 0) return kTRUE;
    TMatrixDSym hessian(n);
    std::vector<int> lo(n);
    std::vector<double> step(n);

    // get 3 points for each parameter

    for (int i = 0; i < n; i++) {
      const int par  = fNonConstMap[i];
      const int size = fAllowedValues[par].size();
      const int bin  = fStateVectorMin[par];
      if (size < 3) return kFALSE;
      lo[i]   = std::clamp(bin - 1, 0, size - 3);
      step[i] = 0.5 * (fAllowedValues[par][lo[i] + 2] - fAllowedValues[par][lo[i]]);
      if (step[i] <= 0) return kFALSE;
    }

    // evak if cgu2 for or two params, others get min from the grid
    std::vector<double> point = fParamsMin;
    auto eval                 = [&](int i, int bi, int j = -1, int bj = 0) {
      const int pi = fNonConstMap[i];
      const int pj = j >= 0 ? fNonConstMap[j] : -1;
      // do not double count minimum
      if (bi == fStateVectorMin[pi] && (pj < 0 || bj == fStateVectorMin[pj])) { return 0.0; }
      point[pi] = fAllowedValues[pi][bi];
      if (pj >= 0) point[pj] = fAllowedValues[pj][bj];
      const double chi = (*fFunc)(point.data());
      fNCalls++;
      point[pi] = fParamsMin[pi];
      if (pj >= 0) point[pj] = fParamsMin[pj];
      return chi - fGlobMin;
    };

    // hessian diagonals

    for (int i = 0; i < n; i++) {
      const double ym = eval(i, lo[i]);
      const double y0 = eval(i, lo[i] + 1);
      const double yp = eval(i, lo[i] + 2);
      hessian(i, i)   = (yp - 2.0 * y0 + ym) / (step[i] * step[i]);
      if (!std::isfinite(hessian(i, i)) || hessian(i, i) <= 0) return kFALSE;
    }

    // mixed sec. deriveratives

    for (int i = 0; i < n; i++) {
      for (int j = i + 1; j < n; j++) {
        const double pp  = eval(i, lo[i] + 2, j, lo[j] + 2);
        const double pm  = eval(i, lo[i] + 2, j, lo[j]);
        const double mp  = eval(i, lo[i], j, lo[j] + 2);
        const double mm  = eval(i, lo[i], j, lo[j]);
        const double val = (pp - pm - mp + mm) / (4.0 * step[i] * step[j]);
        if (!std::isfinite(val)) return kFALSE;
        hessian(i, j) = val;
        hessian(j, i) = val;
      }
    }

    // covariance = 2 * H^(-1).

    TDecompChol chol(hessian);
    if (!chol.Decompose()) return kFALSE;
    Bool_t status;
    TMatrixDSym inv = chol.Invert(status);
    if (!status) return kFALSE;
    inv *= 2.0;

    //  extend matrix

    for (int i = 0; i < n; i++) {
      const int pi = fNonConstMap[i];
      for (int j = 0; j < n; j++) {
        const int pj        = fNonConstMap[j];
        fCovariance(pi, pj) = inv(i, j);
      }
    }

    // error update

    for (int i = 0; i < GetNParams(); i++) {
      fErrors[i] = std::sqrt(fCovariance(i, i));
    }

    return kTRUE;
  }

  void Minimizer::PrepareDump() {
    if (!fDump) return;
    if (fDumpFile) delete fDumpFile;
    fDumpFile = new Hal::MultiDimFile(fDumpFileName, "recreate");
    for (auto par : fParameters) {
      fDumpFile->GetConfig()->AddParameter(par.GetParName(), par.GetMin(), par.GetMax(), par.GetStepSize());
    }
    fDumpFile->GetConfig()->Init();
    fDumpFile->GetValues()->resize(fParameters.size() + 1);
  }

}  // namespace Hal
