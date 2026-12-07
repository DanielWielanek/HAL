/*
 * StdHistExt.cxx
 *
 *  Created on: 7 gru 2026
 *      Author: daniel
 */

#include "StdHistExt.h"

#include <TArray.h>
#include <TAttLine.h>
#include <TAxis.h>
#include <TCollection.h>
#include <TColor.h>
#include <TH1.h>
#include <TH2.h>
#include <TH3.h>
#include <TLine.h>
#include <TMatrixDfwd.h>
#include <TNamed.h>
#include <TObjArray.h>
#include <TROOT.h>
#include <TRandom.h>
#include <algorithm>
#include <iostream>

#include "Cout.h"
#include "Splines.h"
#include "StdHist.h"
#include "StdMath.h"
#include "StdString.h"

namespace Hal {
  namespace Std {
    namespace Hist {
      namespace {  // anonymous
        void CropAxis(const TAxis* x,
                      Int_t& nbins,
                      std::pair<int, int>& binId,
                      std::pair<double, double>& val,
                      Double_t lmin,
                      Double_t lmax,
                      TString opt) {
          if (opt == "vals") {
            binId.first  = x->FindBin(lmin);
            binId.second = x->FindBin(lmax);
          } else {
            binId.first  = lmin;
            binId.second = lmax;
          }
          binId.first  = TMath::Max(1, binId.first);
          binId.second = TMath::Min(binId.second, x->GetNbins());
          val.first    = x->GetBinLowEdge(binId.first);
          val.second   = x->GetBinUpEdge(binId.second);
          nbins        = binId.second - binId.first + 1;
        };
      }  // namespace
      TH1D* Crop1D(const TH1& h, Double_t min, Double_t max, TString option) {
        std::pair<int, int> binsX;
        std::pair<double, double> valsX;
        Int_t nBins = 0;
        CropAxis(h.GetXaxis(), nBins, binsX, valsX, min, max, option);

        TH1D* nh  = new TH1D(h.GetName(), h.GetTitle(), nBins, valsX.first, valsX.second);
        int count = 0;
        for (int i = binsX.first; i <= binsX.second; i++) {
          nh->SetBinContent(++count, h.GetBinContent(i));
          nh->SetBinError(count, h.GetBinError(i));
        }
        return nh;
      }

      TH2D* Crop2D(const TH2& h, Double_t minX, Double_t maxX, Double_t minY, Double_t maxY, TString option) {
        Int_t nBinsX, nBinsY;
        std::pair<int, int> binsX, binsY;
        std::pair<double, double> valsX, valsY;
        CropAxis(h.GetXaxis(), nBinsX, binsX, valsX, minX, maxX, option);
        CropAxis(h.GetYaxis(), nBinsY, binsY, valsY, minY, maxY, option);
        TH2D* nh   = new TH2D(h.GetName(), h.GetTitle(), nBinsX, valsX.first, valsX.second, nBinsY, valsY.first, valsY.second);
        int countX = 0;
        int countY = 0;
        for (int i = binsX.first; i <= binsX.second; i++) {
          ++countX;
          for (int j = binsY.first; j <= binsY.second; j++) {
            ++countY;
            nh->SetBinContent(countX, countY, h.GetBinContent(i, j));
            nh->SetBinError(countX, countY, h.GetBinError(i, j));
          }
        }
        return nh;
      }

      TH3D* Crop3D(const TH3& h,
                   Double_t minX,
                   Double_t maxX,
                   Double_t minY,
                   Double_t maxY,
                   Double_t minZ,
                   Double_t maxZ,
                   TString option) {
        std::pair<int, int> X, Y, Z;
        std::pair<double, double> valsX, valsY, valsZ;

        Int_t nBinsX, nBinsY, nBinsZ;
        CropAxis(h.GetXaxis(), nBinsX, X, valsX, minX, maxX, option);
        CropAxis(h.GetYaxis(), nBinsY, Y, valsY, minY, maxY, option);
        CropAxis(h.GetZaxis(), nBinsZ, Z, valsZ, minZ, maxZ, option);
        TH3D* nh   = new TH3D(h.GetName(),
                            h.GetTitle(),
                            nBinsX,
                            valsX.first,
                            valsX.second,
                            nBinsY,
                            valsY.first,
                            valsY.second,
                            nBinsZ,
                            valsZ.first,
                            valsZ.second);
        int countX = 0;
        int countY = 0;
        int countZ = 0;
        for (int i = X.first; i <= X.second; i++) {
          ++countX;
          countY = 0;
          for (int j = Y.first; j <= Y.second; j++) {
            ++countY;
            countZ = 0;
            for (int k = Z.first; k <= Z.second; k++) {
              ++countZ;
              nh->SetBinContent(countX, countY, countZ, h.GetBinContent(i, j, k));
              nh->SetBinError(countX, countY, countZ, h.GetBinError(i, j, k));
            }
          }
        }
        return nh;
      }

      TH1D* SmearHistogram(TH1D* input_histogram, TH2D* smear_matrix, Option_t* opt) {
        TString option = opt;
        Bool_t bad_map = kFALSE;
        if (input_histogram->GetNbinsX() != smear_matrix->GetNbinsX()) {
          if (!option.Contains("forced")) Hal::Cout::PrintInfo("Incompatible histograms for smearing", Hal::EInfo::kWarning);
          bad_map = kTRUE;
        }
        if (input_histogram->GetNbinsX() != smear_matrix->GetNbinsY()) {
          if (!option.Contains("forced")) Hal::Cout::PrintInfo("Incompatible histograms for smearing", Hal::EInfo::kWarning);
          bad_map = kTRUE;
        }
        if (option.Contains("forced") && bad_map) {
          Hal::Spline2D* m_map = new Hal::Spline2D(smear_matrix);
          m_map->Refit();
          TH2D* smear_new = new TH2D("smear_temp",
                                     "smear_temp",
                                     input_histogram->GetNbinsX(),
                                     input_histogram->GetXaxis()->GetXmin(),
                                     input_histogram->GetXaxis()->GetXmax(),
                                     input_histogram->GetNbinsX(),
                                     input_histogram->GetXaxis()->GetXmin(),
                                     input_histogram->GetXaxis()->GetXmax());
          for (int i = 0; i <= input_histogram->GetNbinsX() + 1; i++) {
            Double_t x = smear_new->GetXaxis()->GetBinCenter(i);
            for (int j = 0; j <= input_histogram->GetNbinsX() + 1; j++) {
              Double_t y = smear_new->GetYaxis()->GetBinCenter(j);
              if (m_map->Eval(x, y) >= 0) {
                smear_new->SetBinContent(i, j, m_map->Eval(x, y));
                smear_new->SetBinError(i, j, m_map->GetError(x, y));
              }
            }
          }
          smear_matrix = smear_new;
          delete m_map;
        } else {
          if (bad_map) return NULL;
        }

        TH1D* cloned = (TH1D*) input_histogram->Clone(Form("%s_smeared", input_histogram->GetName()));
        cloned->Reset();
        Int_t N = smear_matrix->GetNbinsX() + 2;

        TH2D* norm_matrix = smear_matrix;  //(TH2D*)smear_matrix->Clone("temp");
        for (int i = 0; i <= N - 1; i++) {
          Double_t val = 0;
          for (int j = 0; j < N; j++) {
            val += smear_matrix->GetBinContent(i, j);
          }
          for (int j = 0; j < N; j++) {
            if (val != 0) {
              norm_matrix->SetBinContent(i, j, smear_matrix->GetBinContent(i, j) / val);
              norm_matrix->SetBinError(i, j, smear_matrix->GetBinError(i, j) / val);
            } else {
              Double_t diag = 0.0;
              if (j == i) diag = 1.0;
              norm_matrix->SetBinContent(i, j, diag);
              norm_matrix->SetBinError(i, j, 0);
            }
          }
        }

        TMatrixD AM(N, N);
        TMatrixD AME(N, N);
        TMatrixD XM(N, 1);
        TMatrixD XME(N, 1);
        TMatrixD YM(N, 1), YME(N, 1);

        for (int i = 0; i < N; i++) {
          XM[i][0]  = input_histogram->GetBinContent(i);
          XME[i][0] = input_histogram->GetBinError(i);
          for (int j = 0; j < N; j++) {
            AM[i][j]  = norm_matrix->GetBinContent(j, i);
            AME[i][j] = norm_matrix->GetBinError(j, i);
          }
        }

        if (option.Contains("REV") || option.Contains("rev")) {
          YME = AM * XME;  // TODO approximation !
          AM.Invert();
          YM = AM * XM;
          for (int i = 0; i < N; i++) {
            cloned->SetBinContent(i, YM[i][0]);
            cloned->SetBinError(i, YME[i][0]);
          }
        } else {
          YM            = AM * XM;
          YME           = AM * XME;
          TMatrixD YME2 = AME * XM;
          for (int i = 0; i < N; i++) {
            cloned->SetBinContent(i, YM[i][0]);
            cloned->SetBinError(i, YME[i][0]);
          }
        }
        if (bad_map) delete smear_matrix;
        //		delete norm_matrix;
        return cloned;
      }

      std::vector<Hal::Std::Triplet<Double_t>> TH1ToTriplets(const TH1& histo) {
        std::vector<Hal::Std::Triplet<Double_t>> res;
        for (int i = 1; i <= histo.GetNbinsX(); i++) {
          Hal::Std::Triplet<Double_t> triplet;
          triplet.x = histo.GetXaxis()->GetBinCenter(i);
          triplet.y = histo.GetBinContent(i);
          triplet.z = histo.GetBinError(i);
          res.push_back(triplet);
        }
        return res;
      }

      std::vector<std::pair<Double_t, Double_t>> TH1ToPair(const TH1& histo, TString opt) {
        std::vector<std::pair<Double_t, Double_t>> res;
        std::pair<Double_t, Double_t> el;
        int binLo = 1;
        int binHi = histo.GetNbinsX();
        if (Hal::Std::String::FindParam(opt, "u")) { binLo = 0; }
        if (Hal::Std::String::FindParam(opt, "o")) { binHi++; }
        if (Hal::Std::String::FindParam(opt, "xy")) {
          for (int i = binLo; i <= binHi; i++) {
            el.first  = histo.GetXaxis()->GetBinCenter(i);
            el.second = histo.GetBinContent(i);
            res.push_back(el);
          }
        } else if (Hal::Std::String::FindParam(opt, "ye")) {
          for (int i = binLo; i <= binHi; i++) {
            el.first  = histo.GetBinContent(i);
            el.second = histo.GetBinError(i);
            res.push_back(el);
          }
        } else {
          Hal::Cout::PrintInfo(Form("TH1ToPair cannot recognize option %s", opt.Data()), EInfo::kError);
        }
        return res;
      }

      std::vector<Double_t> ChebyshevInterpolation(const TH1D& histo, Int_t n, Double_t low, Double_t high) {
        if (low == high) {
          low  = histo.GetXaxis()->GetBinLowEdge(0);
          high = histo.GetXaxis()->GetBinUpEdge(histo.GetNbinsX());
        }

        auto vector = Hal::Std::Hist::TH1ToPair(histo);
        return Std::Math::ChebyshevInterpolation(vector, n, low, high);
      }

      std::vector<double> GetAxisCenters(const TH1& obj, Option_t* opt) {
        TString option = opt;
        auto getAxis   = [](TString& opti, const TH1& hst) {
          if (Hal::Std::String::FindParam(opti, "x", kTRUE)) { return hst.GetXaxis(); }
          if (Hal::Std::String::FindParam(opti, "y", kTRUE)) { return hst.GetYaxis(); }
          if (Hal::Std::String::FindParam(opti, "z", kTRUE)) { return hst.GetZaxis(); }
          return (const TAxis*) nullptr;
        };
        auto axis = (const TAxis*) getAxis(option, obj);
        if (axis == nullptr) return std::vector<double>();

        int bins = axis->GetNbins();
        std::vector<double> vec;
        int startbin = 1;
        if (Hal::Std::String::FindParam(option, "o", kTRUE)) {
          startbin = 0;
          bins++;
        }
        for (int i = startbin; i <= bins; i++) {
          vec.push_back(axis->GetBinCenter(i));
        }
        return vec;
      }


      Int_t GetAntiColor(Int_t col) {
        if (col < 0) return -1;

        // Get list of all defined colors
        TObjArray* colors = (TObjArray*) ::ROOT::GetROOT()->GetListOfColors();
        Int_t ncolors     = colors->GetSize();
        // Get existing color at index n
        TColor* color = nullptr;
        if (col < ncolors) color = (TColor*) colors->At(col);
        if (!color) return -1;

        // Get the rgb of the new bright color corresponding to color n
        Float_t r, g, b;

        color->GetRGB(r, g, b);
        r = 1.0 - r;
        b = 1.0 - b;
        g = 1.0 - g;

        // Build the bright color (unless the slot nb is already used)
        Int_t nb       = col + 150;
        TColor* colorb = nullptr;
        if (nb < ncolors) colorb = (TColor*) colors->At(nb);
        if (colorb) return nb;
        colorb = new TColor(nb, r, g, b);
        colorb->SetName(Form("%s_bright", color->GetName()));
        colors->AddAtAndExpand(colorb, nb);
        return nb;
      }

      Bool_t CheckHistogramData(const TH1& h1, const TH1& h2, Double_t thres, Option_t* opt) {
        TString option  = opt;
        Bool_t debug    = Hal::Std::String::FindParam(option, "print", kTRUE);
        Bool_t skiperr  = Hal::Std::String::FindParam(option, "skiperr", kTRUE);
        Bool_t relative = Hal::Std::String::FindParam(option, "rel", kTRUE);
        if (!Hal::Std::Hist::AreSimilar(&h1, &h2, kFALSE)) {
          if (debug) std::cout << __FILE__ << __LINE__ << " histograms are not similiar" << std::endl;
          return kFALSE;
        }
        auto compare = [&](double x1, double e1, double x2, double e2) {
          if (relative) {
            double relval = TMath::Abs((x1 - x2) / x1);
            if (relval > thres) return kFALSE;
          } else {
            if (TMath::Abs(x1 - x2) > thres) return kFALSE;
          }

          if (skiperr) return kTRUE;
          if (relative) {
            double relval = TMath::Abs((e1 - e2) / e1);
            if (relval > thres) return kFALSE;
          } else {
            if (TMath::Abs(e1 - e2) > thres) return kFALSE;
          }
          return kTRUE;
        };
        if (dynamic_cast<const TH3*>(&h1)) {
          auto H1 = static_cast<const TH3*>(&h1);
          auto H2 = static_cast<const TH3*>(&h2);
          for (int i = 1; i <= H1->GetNbinsX(); i++) {
            for (int j = 1; j <= H1->GetNbinsY(); j++) {
              for (int k = 1; k <= H1->GetNbinsZ(); k++) {
                bool compared = compare(
                  H1->GetBinContent(i, j, k), H1->GetBinError(i, j, k), H2->GetBinContent(i, j, k), H2->GetBinError(i, j, k));
                if (!compared) {
                  if (debug) { std::cout << "Detected difference at bin " << i << " " << j << " " << k << std::endl; }
                  return kFALSE;
                }
              }
            }
          }
        } else if (dynamic_cast<const TH2*>(&h1)) {
          auto H1 = static_cast<const TH2*>(&h1);
          auto H2 = static_cast<const TH2*>(&h2);
          for (int i = 1; i <= H1->GetNbinsX(); i++) {
            for (int j = 1; j <= H1->GetNbinsY(); j++) {
              bool compared =
                compare(H1->GetBinContent(i, j), H1->GetBinError(i, j), H2->GetBinContent(i, j), H2->GetBinError(i, j));
              if (!compared) {
                if (debug) { std::cout << "Detected difference at bin " << i << " " << j << " " << std::endl; }
                return kFALSE;
              }
            }
          }
        } else {
          auto H1 = static_cast<const TH1*>(&h1);
          auto H2 = static_cast<const TH1*>(&h2);
          for (int i = 1; i <= H1->GetNbinsX(); i++) {
            bool compared = compare(H1->GetBinContent(i), H1->GetBinError(i), H2->GetBinContent(i), H2->GetBinError(i));
            if (!compared) {
              if (debug) { std::cout << "Detected difference at bin " << i << " " << std::endl; }
              return kFALSE;
            }
          }
        }
        return kTRUE;
      }

      Bool_t TestHistogram(const TH1& h1,
                           const TH1& h2,
                           Bool_t axes,
                           Bool_t names,
                           Bool_t values,
                           Bool_t errors,
                           Bool_t overflow,
                           Double_t thres,
                           Bool_t print) {
        if (h1.IsA() != h2.IsA()) return kFALSE;

        if (h1.GetDimension() != h2.GetDimension()) return kFALSE;

        if (axes || names) {
          auto testAxis = [&](const TAxis* a1, const TAxis* a2) -> Bool_t {
            if (axes) {
              if (a1->GetNbins() != a2->GetNbins()) return kFALSE;
              if (a1->GetXmin() != a2->GetXmin()) return kFALSE;
              if (a1->GetXmax() != a2->GetXmax()) return kFALSE;
            }
            if (names) {
              if (strcmp(a1->GetTitle(), a2->GetTitle()) != 0) return kFALSE;
            }
            return kTRUE;
          };

          if (!testAxis(h1.GetXaxis(), h2.GetXaxis())) return kFALSE;
          if (h1.GetDimension() >= 2)
            if (!testAxis(h1.GetYaxis(), h2.GetYaxis())) return kFALSE;
          if (h1.GetDimension() >= 3)
            if (!testAxis(h1.GetZaxis(), h2.GetZaxis())) return kFALSE;
        }

        int startBin = 1;
        int endBinX  = h1.GetNbinsX();
        int endBinY  = h1.GetNbinsY();
        int endBinZ  = h1.GetNbinsZ();
        if (overflow) {
          startBin = 0;
          ++endBinX;
          ++endBinY;
          ++endBinZ;
        }
        auto check = [&](double a, double ae, double b, double be, std::vector<int> pos) {
          if (values && (TMath::Abs(a - b) > thres)) {
            if (print) {
              std::cout << "Different values [";
              for (auto i : pos) {
                std::cout << i << " ";
              }
              std::cout << "] " << a << " vs " << b << std::endl;
            }
            return false;
          }
          if (errors && (TMath::Abs(ae - be) > thres)) {
            if (print) {
              std::cout << "Different errors [";
              for (auto i : pos) {
                std::cout << i << " ";
              }
              std::cout << "] " << ae << " vs " << be << std::endl;
            }
            return false;
          }
          return true;
        };


        if (h1.GetDimension() == 3) {
          for (int i = startBin; i <= endBinX; i++) {
            for (int j = startBin; j <= endBinY; j++) {
              for (int k = startBin; k <= endBinZ; k++) {
                double a  = h1.GetBinContent(i, j, k);
                double b  = h2.GetBinContent(i, j, k);
                double ae = h1.GetBinError(i, j, k);
                double be = h2.GetBinError(i, j, k);
                if (!check(a, ae, b, be, {i, j, k})) return kFALSE;
              }
            }
          }
        } else if (h1.GetDimension() == 2) {
          for (int i = startBin; i <= endBinX; i++) {
            for (int j = startBin; j <= endBinY; j++) {
              double a  = h1.GetBinContent(i, j);
              double b  = h2.GetBinContent(i, j);
              double ae = h1.GetBinError(i, j);
              double be = h2.GetBinError(i, j);
              if (!check(a, ae, b, be, {i, j})) return kFALSE;
            }
          }
        } else {
          for (int i = startBin; i <= endBinX; i++) {
            double a  = h1.GetBinContent(i);
            double b  = h2.GetBinContent(i);
            double ae = h1.GetBinError(i);
            double be = h2.GetBinError(i);
            if (!check(a, ae, b, be, {i})) return kFALSE;
          }
        }
        return kTRUE;
      }

      Double_t GetTrimmedMean(const TH1& h, Double_t trimFraction, Bool_t underover) {
        std::vector<double> values;
        int startBin = 1;
        int endBinX  = h.GetNbinsX();
        int endBinY  = h.GetNbinsY();
        int endBinZ  = h.GetNbinsZ();
        if (underover) {
          startBin = 0;
          ++endBinX;
          ++endBinY;
          ++endBinZ;
        }
        if (h.GetDimension() == 3) {
          for (int i = startBin; i <= endBinX; i++) {
            for (int j = startBin; j <= endBinY; j++) {
              for (int k = startBin; k <= endBinZ; k++) {
                values.push_back(h.GetBinContent(i, j, k));
              }
            }
          }
        } else if (h.GetDimension() == 2) {
          for (int i = startBin; i <= endBinX; i++) {
            for (int j = startBin; j <= endBinY; j++) {
              values.push_back(h.GetBinContent(i, j));
            }
          }
        } else {
          for (int i = startBin; i <= endBinX; i++) {
            values.push_back(h.GetBinContent(i));
          }
        }
        std::sort(values.begin(), values.end());

        int n        = values.size();
        int cut      = static_cast<int>(trimFraction * n);
        double count = 0, sum = 0;
        for (int i = cut; i < n - cut; i++) {
          count++;
          sum += values[i];
        }
        return sum / count;
      }

      TH1* ExtendToUnderFlowOverFlow(const TH1& h) {
        TH1* res = nullptr;
        Int_t binsX, binsY, binsZ;
        Double_t minX, minY, minZ, maxX, maxY, maxZ;
        Hal::Std::Hist::GetAxisPar(h, binsX, minX, maxX, "x");
        Hal::Std::Hist::GetAxisPar(h, binsY, minY, maxY, "y");
        Hal::Std::Hist::GetAxisPar(h, binsZ, minZ, maxZ, "z");
        Double_t dx   = h.GetXaxis()->GetBinWidth(1);
        Double_t dy   = h.GetYaxis()->GetBinWidth(1);
        Double_t dz   = h.GetZaxis()->GetBinWidth(1);
        TString title = h.GetTitle();
        TString name  = h.GetName();

        if (h.InheritsFrom("TH3")) {  // 3D histo
          res = new TH3D(
            name, title, binsX + 2, minX - dx, maxX + dx, binsY + 2, minY - dy, maxY + dy, binsZ + 2, minZ - dz, maxZ + dz);
          for (int i = 0; i <= binsX + 1; i++) {
            for (int j = 0; j <= binsY + 1; j++) {
              for (int k = 0; k <= binsZ + 1; k++) {
                res->SetBinContent(i + 1, j + 1, k + 1, h.GetBinContent(i, j, k));
                res->SetBinError(i + 1, j + 1, k + 1, h.GetBinError(i, j, k));
              }
            }
          }
        } else if (h.InheritsFrom("TH2")) {
          res = new TH2D(name, title, binsX + 2, minX - dx, maxX + dx, binsY + 2, minY - dy, maxY + dy);
          for (int i = 0; i <= binsX + 1; i++) {
            for (int j = 0; j <= binsY + 1; j++) {
              res->SetBinContent(i + 1, j + 1, h.GetBinContent(i, j));
              res->SetBinError(i + 1, j + 1, h.GetBinError(i, j));
            }
          }
        } else {
          res = new TH1D(name, title, binsX + 2, minX - dx, maxX + dx);
          for (int i = 0; i <= binsX + 1; i++) {
            res->SetBinContent(i + 1, h.GetBinContent(i));
            res->SetBinError(i + 1, h.GetBinError(i));
          }
        }
        return res;
      }

      void HistogramEdges(TH1* h, TString option, Double_t value) {
        Char_t axis = 'x';
        enum eFill { kByVal, kByNeighbour };
        enum eBin { kFirst, kLast };
        if (option.Contains("y")) { axis = 'y'; }
        if (option.Contains("z")) { axis = 'z'; }
        eBin bin = kFirst;
        if (option.Contains("ov")) { bin = kLast; }
        eFill fill = kByNeighbour;
        if (option.Contains("val")) {
          fill = kByVal;
        } else if (h->InheritsFrom("TH3")) {
          if (axis == 'z') {
            for (int i = 0; i <= h->GetNbinsX(); i++) {
              for (int j = 0; j < h->GetNbinsY(); j++) {
                switch (bin) {
                  case kFirst: {
                    switch (fill) {
                      case kByNeighbour: {
                        h->SetBinContent(i, j, 0, h->GetBinContent(i, j, 1));
                      } break;
                      case kByVal: {
                        h->SetBinContent(i, j, 0, value);
                      } break;
                    }
                  } break;
                  case kLast: {
                    switch (fill) {
                      case kByNeighbour: {
                        h->SetBinContent(i, j, h->GetNbinsX() + 1, h->GetBinContent(i, j, 1));
                      } break;
                      case kByVal: {
                        h->SetBinContent(i, j, h->GetNbinsX() + 1, value);
                      } break;
                    }
                  } break;
                }
              }
            }
          } else if (axis == 'y') {
            for (int i = 0; i <= h->GetNbinsX(); i++) {
              for (int j = 0; j < h->GetNbinsZ(); j++) {
                switch (bin) {
                  case kFirst: {
                    switch (fill) {
                      case kByNeighbour: {
                        h->SetBinContent(i, 0, j, h->GetBinContent(i, 1, j));
                      } break;
                      case kByVal: {
                        h->SetBinContent(i, 0, j, value);
                      } break;
                    }
                  } break;
                  case kLast: {
                    switch (fill) {
                      case kByNeighbour: {
                        h->SetBinContent(i, h->GetNbinsX() + 1, j, h->GetBinContent(i, 1, j));
                      } break;
                      case kByVal: {
                        h->SetBinContent(i, h->GetNbinsX() + 1, j, value);
                      } break;
                    }
                  } break;
                }
              }
            }
          } else {  // x
            for (int i = 0; i <= h->GetNbinsY(); i++) {
              for (int j = 0; j < h->GetNbinsZ(); j++) {
                switch (bin) {
                  case kFirst: {
                    switch (fill) {
                      case kByNeighbour: {
                        h->SetBinContent(0, i, j, h->GetBinContent(1, i, j));
                      } break;
                      case kByVal: {
                        h->SetBinContent(0, i, j, value);
                      } break;
                    }
                  } break;
                  case kLast: {
                    switch (fill) {
                      case kByNeighbour: {
                        h->SetBinContent(h->GetNbinsX() + 1, i, j, h->GetBinContent(1, i, j));
                      } break;
                      case kByVal: {
                        h->SetBinContent(h->GetNbinsX() + 1, i, j, value);
                      } break;
                    }
                  } break;
                }
              }
            }
          }
        } else if (h->InheritsFrom("TH2")) {
          if (axis == 'y') {
            for (int i = 0; i <= h->GetNbinsX() + 1; i++) {
              switch (bin) {
                case kFirst: {
                  switch (fill) {
                    case kByNeighbour: {
                      h->SetBinContent(i, 0, h->GetBinContent(i, 1));
                    } break;
                    case kByVal: {
                      h->SetBinContent(i, 0, value);
                    } break;
                  }
                } break;
                case kLast: {
                  switch (fill) {
                    case kByNeighbour: {
                      h->SetBinContent(i, h->GetNbinsY() + 1, h->GetBinContent(i, h->GetNbinsY()));
                    } break;
                    case kByVal: {
                      h->SetBinContent(i, h->GetNbinsY() + 1, value);
                    } break;
                  }
                } break;
              }
            }
          } else {  // axis x
            for (int i = 0; i <= h->GetNbinsY() + 1; i++) {
              switch (bin) {
                case kFirst: {
                  switch (fill) {
                    case kByNeighbour: {
                      h->SetBinContent(0, i, h->GetBinContent(1, i));
                    } break;
                    case kByVal: {
                      h->SetBinContent(0, i, value);
                    } break;
                  }
                } break;
                case kLast: {
                  switch (fill) {
                    case kByNeighbour: {
                      h->SetBinContent(h->GetNbinsX() + 1, i, h->GetBinContent(h->GetNbinsX(), i));
                    } break;
                    case kByVal: {
                      h->SetBinContent(h->GetNbinsX() + 1, i, value);
                    } break;
                  }
                } break;
              }
            }
          }

        } else {  // TH1
          if (bin == kFirst) {
            if (fill == kByVal) { h->SetBinContent(0, value); }
            if (fill == kByNeighbour) { h->SetBinContent(0, h->GetBinContent(1)); }
          }
          if (bin == kLast) {
            if (fill == kByVal) { h->SetBinContent(h->GetNbinsX() + 1, value); }
            if (fill == kByNeighbour) { h->SetBinContent(h->GetNbinsX() + 1, h->GetBinContent(h->GetNbinsX())); }
          }
        }
      }

      void HistogramExtend(TH1* h, Char_t axis, Double_t factor) {
        TAxis* x = NULL;
        switch (axis) {
          case 'y': {
            x = h->GetYaxis();
          } break;
          case 'z': {
            x = h->GetZaxis();
          } break;
          default: {
            x = h->GetXaxis();
          } break;
        }
        if (x->IsVariableBinSize()) {
          const TArrayD* ar = x->GetXbins();
          Int_t size        = ar->GetSize();
          Double_t* edges   = new Double_t[size];
          for (int i = 0; i < ar->GetSize(); i++) {
            edges[i] = ar->At(i) * factor;
          }
          x->Set(size - 1, edges);
          delete[] edges;
        } else {
          x->Set(x->GetNbins(), x->GetXmin() * factor, x->GetXmax() * factor);
        }
        h->ResetStats();
      }

      void DrawDiagonalBins(const TH2& sample, Double_t x, Double_t y, TString opt, Color_t color, Int_t width) {
        Double_t x1 = sample.GetXaxis()->GetBinLowEdge(sample.GetXaxis()->FindBin(x));
        Double_t y1 = sample.GetYaxis()->GetBinLowEdge(sample.GetYaxis()->FindBin(y));
        Double_t x2 = sample.GetXaxis()->GetBinUpEdge(sample.GetXaxis()->FindBin(x));
        Double_t y2 = sample.GetYaxis()->GetBinUpEdge(sample.GetYaxis()->FindBin(y));
        std::vector<TLine*> lines;
        lines.push_back(new TLine(x1, y1, x1, y2));
        lines.push_back(new TLine(x2, y1, x2, y2));
        lines.push_back(new TLine(x1, y1, x2, y1));
        lines.push_back(new TLine(x1, y2, x2, y2));
        if (Hal::Std::String::FindParam(opt, "x")) {
          lines.push_back(new TLine(x1, y1, x2, y2));
          lines.push_back(new TLine(x1, y2, x2, y1));
        } else if (Hal::Std::String::FindParam(opt, "l")) {
          lines.push_back(new TLine(x1, y1, x2, y2));
        } else if (Hal::Std::String::FindParam(opt, "r")) {
          lines.push_back(new TLine(x1, y2, x2, y1));
        }
        for (auto line : lines) {
          line->SetLineColor(color);
          line->SetLineWidth(width);
          line->Draw("SAME");
        }
      }
    }  // namespace Hist
  }  // namespace Std
} /* namespace Hal */
