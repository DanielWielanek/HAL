/*
 * FluctuationMath.cxx
 *
 *  Created on: 31 sie 2017
 *      Author: Daniel Wielanek
 *		E-mail: daniel.wielanek@gmail.com
 *		Warsaw University of Technology, Faculty of Physics
 */
#include "FluctuationMath.h"

#include <TMath.h>
#include <cmath>
#include <iostream>
#include <limits>
#include <memory>

namespace Hal {
  FluctuationMath::FluctuationMath() :
    fN(0),
    fTollerance(5),
    fNError(0),
    fOmega(0),
    fSSigma(0),
    fKappaSigma(0),
    fOmegaError(0),
    fSigmaError(0),
    fKappaError(0),
    fNSample(10) {
    for (auto& m : fM)
      m = 0.0;
  }

  void FluctuationMath::GetVals(Double_t& min, Double_t& max, Double_t val, Double_t error) {
    min = val - TMath::Abs(error);
    max = val + TMath::Abs(error);
  }

  void FluctuationMath::SetHistoTH1D(TH1D* h, TString opt) {
    Calc(h);
    if (opt == "") {
      CalcError(h);
    } else {
      CalcErrorMagic(h);
    }
  }

  void FluctuationMath::Calc(TH1D* h) {
    std::unique_ptr<TH1D> hh(static_cast<TH1D*>(h->Clone()));
    hh->SetDirectory(nullptr);
    FluctuationMath stat;
    const Long64_t entries = h->Integral(1, h->GetNbinsX());
    const double nan       = std::numeric_limits<double>::quiet_NaN();
    fNError = fOmegaError = fSigmaError = fKappaError = nan;
    if (entries <= 0 || fNSample < 2) return;
    double mean[4] = {};
    double m2[4]   = {};
    for (int i = 0; i < fNSample; i++) {
      hh->Reset();
      for (Long64_t j = 0; j < entries; j++) {
        hh->Fill(h->GetRandom());
      }
      stat.Calc(hh.get());
      const double vals[4] = {stat.GetMean(), stat.GetOmega(), stat.GetSSigma(), stat.GetKappaSigma()};
      for (int j = 0; j < 4; j++) {
        const double delta = vals[j] - mean[j];
        mean[j] += delta / (i + 1);
        m2[j] += delta * (vals[j] - mean[j]);
      }
    }
    fNError     = std::sqrt(m2[0] / (fNSample - 1));
    fOmegaError = std::sqrt(m2[1] / (fNSample - 1));
    fSigmaError = std::sqrt(m2[2] / (fNSample - 1));
    fKappaError = std::sqrt(m2[3] / (fNSample - 1));
  }

  Double_t FluctuationMath::GetCentralMoment(Int_t i) const {
    if (i < 2 || i > 4) {
      std::cout << "wrong mu index" << std::endl;
      return 0;
    } else {
      return fM[i];
    }
  }

  void FluctuationMath::CalcError(TH1D* h) {
    TH1D* hh              = (TH1D*) h->Clone("temp_boostrap");
    FluctuationMath* stat = new FluctuationMath();
    Double_t range_min[4], range_max[4];
    GetVals(range_min[0], range_max[0], GetMean(), GetMean() * 2.5);
    GetVals(range_min[1], range_max[1], GetOmega(), GetOmega() * 2.5);
    GetVals(range_min[2], range_max[2], GetSSigma(), GetSSigma() * 2.5);
    GetVals(range_min[3], range_max[3], GetKappaSigma(), GetKappaSigma() * 2.5);
    Bool_t stat_ok = kFALSE;
    while (!stat_ok) {
      TH1D* mean  = new TH1D("mean", "mean", 1000, range_min[0], range_max[0]);
      TH1D* omega = new TH1D("omega", "omega", 1000, range_min[1], range_max[1]);
      TH1D* sigma = new TH1D("sigma", "sigma", 1000, range_min[2], range_max[2]);
      TH1D* kappa = new TH1D("kapa", "kappa", 1000, range_min[3], range_max[3]);
      for (int i = 0; i < fNSample; i++) {
        hh->Reset();
        for (int j = 0; j < h->GetEntries(); j++) {
          hh->Fill(h->GetRandom());
        }
        stat->Calc(hh);
        omega->Fill(stat->GetOmega());
        sigma->Fill(stat->GetSSigma());
        kappa->Fill(stat->GetKappaSigma());
        mean->Fill(stat->GetMean());
      }
      fOmegaError = omega->GetRMS();
      fSigmaError = sigma->GetRMS();
      fKappaError = kappa->GetRMS();
      fNError     = mean->GetRMS();
      stat_ok     = kTRUE;
      if (fNError > (1.0 / fTollerance) * TMath::Abs(range_min[0] - range_max[0])) {
        stat_ok = kFALSE;
        std::cout << " need to recalcuate because of mean" << std::endl;
        Double_t step = TMath::Abs(range_min[0] - range_max[0]);
        std::cout << Form(" used range %4.3f - %4.3f [%4.3f ] calculated error "
                          "was %4.3f ",
                          range_min[0],
                          range_max[0],
                          step,
                          fNError)
                  << std::endl;
        GetVals(range_min[0], range_max[0], GetMean(), GetMeanError() * fTollerance * 2.0);
        step = TMath::Abs(range_min[0] - range_max[0]);
        std::cout << Form(" new  range %4.3f - %4.3f [%4.3f ] ", range_min[0], range_max[0], step) << std::endl;
      }
      if (fOmegaError > (1.0 / fTollerance) * TMath::Abs(range_min[1] - range_max[1])) {
        stat_ok = kFALSE;
        std::cout << " need to recalcuate because of omega" << std::endl;
        Double_t step = TMath::Abs(range_min[1] - range_max[1]);
        std::cout << Form(" used range %4.3f - %4.3f [%4.3f ] calculated error "
                          "was %4.3f ",
                          range_min[1],
                          range_max[1],
                          step,
                          fOmegaError)
                  << std::endl;
        GetVals(range_min[1], range_max[1], GetOmega(), GetOmegaError() * fTollerance * 2.0);
        step = TMath::Abs(range_min[1] - range_max[1]);
        std::cout << Form(" new  range %4.3f - %4.3f [%4.3f ] ", range_min[1], range_max[1], step) << std::endl;
      }
      if (fSigmaError > (1.0 / fTollerance) * TMath::Abs(range_min[2] - range_max[2])) {
        stat_ok = kFALSE;
        std::cout << " need to recalcuate because of sigma" << std::endl;
        Double_t step = TMath::Abs(range_min[2] - range_max[2]);
        std::cout << Form(" used range %4.3f - %4.3f [%4.3f ] calculated error "
                          "was %4.3f ",
                          range_min[2],
                          range_max[2],
                          step,
                          fSigmaError)
                  << std::endl;
        step = TMath::Abs(range_min[2] - range_max[2]);
        GetVals(range_min[2], range_max[2], GetSSigma(), GetSSigmaError() * fTollerance * 2.0);
        std::cout << Form(" new  range %4.3f - %4.3f [%4.3f ] ", range_min[2], range_max[2], step) << std::endl;
      }
      if (fKappaError > (1.0 / fTollerance) * TMath::Abs(range_min[3] - range_max[3])) {
        stat_ok = kFALSE;
        std::cout << " need to recalcuate because of kappa" << std::endl;
        Double_t step = TMath::Abs(range_min[3] - range_max[3]);
        std::cout << Form(" used range %4.3f - %4.3f [%4.3f ] calculated error "
                          "was %4.3f ",
                          range_min[3],
                          range_max[3],
                          step,
                          fKappaError)
                  << std::endl;
        GetVals(range_min[3], range_max[3], GetKappaSigma(), GetKappaSigmaError() * fTollerance * 2.0);
        step = TMath::Abs(range_min[3] - range_max[3]);
        std::cout << Form(" new  range %4.3f - %4.3f [%4.3f ] ", range_min[3], range_max[3], step) << std::endl;
      }
      delete omega;
      delete mean;
      delete sigma;
      delete kappa;
    }
    delete stat;
    delete hh;
  }

  void FluctuationMath::CalcErrorMagic(TH1D* h) {
    std::unique_ptr<TH1D> hh(static_cast<TH1D*>(h->Clone()));
    hh->SetDirectory(nullptr);

    FluctuationMath stat;

    const double entries = h->Integral(1, h->GetNbinsX());
    const double nan     = std::numeric_limits<double>::quiet_NaN();

    fNError = fOmegaError = fSigmaError = fKappaError = nan;

    if (entries <= 1.0) return;

    double mean[4] = {};
    double m2[4]   = {};
    double sumW    = 0.0;

    for (int i = 1; i <= h->GetNbinsX(); i++) {
      const double n = h->GetBinContent(i);
      if (n <= 0.0) continue;

      hh->SetBinContent(i, n - 1.0);
      stat.Calc(hh.get());
      hh->SetBinContent(i, n);

      const double vals[4] = {stat.GetMean(), stat.GetOmega(), stat.GetSSigma(), stat.GetKappaSigma()};

      sumW += n;

      for (int j = 0; j < 4; j++) {
        const double delta = vals[j] - mean[j];
        mean[j] += n * delta / sumW;
        m2[j] += n * delta * (vals[j] - mean[j]);
      }
    }

    const double factor = (entries - 1.0) / entries;

    fNError     = std::sqrt(factor * m2[0]);
    fOmegaError = std::sqrt(factor * m2[1]);
    fSigmaError = std::sqrt(factor * m2[2]);
    fKappaError = std::sqrt(factor * m2[3]);
  }

  FluctuationMath::~FluctuationMath() {
    // TODO Auto-generated destructor stub
  }
}  // namespace Hal
