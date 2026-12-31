/*
 * StdHistExt.h
 *
 *  Created on: 7 gru 2026
 *      Author: daniel
 */

#ifndef HAL_FEATURES_STD_STDHISTEXT_H_
#define HAL_FEATURES_STD_STDHISTEXT_H_

#include <RtypesCore.h>
#include <TString.h>
#include <utility>
#include <vector>

#include "StdTypes.h"

class TH1;
class TH2;
class TH3;
class TH1D;
class TH2D;
class TH3D;

namespace Hal {
  namespace Std {
    namespace Hist {
      /**
       * "smears" histogram with given "smear matrix"
       * important note: this version doesn't take into account uncertaitnies of smear
       * matrix The [i][j] bin say that in i-th bin goes to j-th bin with given weight
       * in other words on X you plot mc data whreas on Y reconstructed data
       * therefore matrix of transformation should be filled like
       * Fill(old_val,new_val,prob) probability doesn't need to be normalized.
       * @param input_histogram
       * @param smear_matrix
       * @param opt
       * @return if REV then reverse equation, if "ov" normalize last martix elements
       * - assume that from overflow bins balance with if "forced" - try "magic map
       * rebinning"
       */
      TH1D* SmearHistogram(TH1D* input_histogram, const TH2D* smear_matrix, Option_t* opt = "");
      /**
       * make new histogram only with copy of the original histogram
       * @param h
       * @param min
       * @param max
       * @param opt - vals - crop by value, bin - crop by bin
       * @return
       */
      TH1D* Crop1D(const TH1& h, Double_t min, Double_t max, TString opt = "vals");
      /**
       * make new histogram only with copy of the original histogram
       * @param h
       * @param minX
       * @param maxX
       * @param minY
       * @param maxY
       * @param opt - vals - crop by value, bin - crop by bin
       * @return
       */
      TH2D* Crop2D(const TH2& h, Double_t minX, Double_t maxX, Double_t minY, Double_t maxY, TString opt = "vals");
      /**
       * make new histogram only with copy of the original histogram
       * @param h
       * @param minX
       * @param maxX
       * @param minY
       * @param maxY
       * @param minZ
       * @param maxZ
       * @param opt - vals - crop by value, bin - crop by bin
       * @return
       */
      TH3D* Crop3D(const TH3& h,
                   Double_t minX,
                   Double_t maxX,
                   Double_t minY,
                   Double_t maxY,
                   Double_t minZ,
                   Double_t maxZ,
                   TString opt = "vals");
      /**
       *  convert histogram into vecto of triples = x - bin center value, y = bin content, z - bin error
       * @param histo
       * @return
       */
      std::vector<Hal::Std::Triplet<Double_t>> TH1ToTriplets(const TH1& histo);
      /**
       * convert histogram int vector of std pairs
       * @param histo
       * @param option - "xy"- set x as first set y as second
       * option "ye" - set y as first, error as second, optional arguments "u" for underflow and "o" for overflow bins eg. xyu
       * @return
       */
      std::vector<std::pair<Double_t, Double_t>> TH1ToPair(const TH1& histo, TString opt = "xy");
      /**
       *
       * @param histo
       * @param n - poly degree
       * @param low - lower range
       * @param high - upper range
       * @return parameters of chebyshev polynomial [0]+x*[1]+...
       */
      std::vector<Double_t> ChebyshevInterpolation(const TH1D& histo, Int_t n, Double_t low = 0, Double_t high = 0);
      /**
       *
       * @param obj
       * @param opt parameter x y or z for given axis if o - include also overflow/underflow bins
       * @return array with get bin center valvues for given axis
       */
      std::vector<double> GetAxisCenters(const TH1& obj, Option_t* opt = "x");
      /**
       * calculate mean by rejecting lowest and highest values (defined by threshold).
       * E.g. if threshould = 0.1 then only 80% bins is used to calculate mean
       * @param h
       * @param trimFraction
       * @param underover - include under/overflow bins
       * @return
       */
      Double_t GetTrimmedMean(const TH1& h, Double_t trimFraction = 0.1, Bool_t underover = false);
      /**
       * get index of oposite color
       * @param col
       * @return
       */
      Int_t GetAntiColor(Int_t col);
      /**
       * check if two histograms contain the same data (check only bin content not range etc.)
       * @param h1 first histogram to compare
       * @param h2 second histogram to compare
       * @param thres different threshold
       * @param opt checking option:
       *  print - print different bins
       *  skiperr - do not check errors
       *  rel - threshold is relative (if (content_a-content_b)content_a<threshold no error is reported)
       * @return
       */
      Bool_t CheckHistogramData(const TH1& h1, const TH1& h2, Double_t thres = 0, Option_t* opt = "");
      /**
       * tests if histograms are the same
       * @param h1
       * @param h2
       * @param axes test axis  ranges, number of bins
       * @param names test axis names
       * @param values test bin contents
       * @param errors test bin errors
       * @param overflow test over/underflow bins
       * @param thres - threshold of tollerance (in absolute values)
       * @param print - print what is wrong
       * @return
       */
      Bool_t TestHistogram(const TH1& h1,
                           const TH1& h2,
                           Bool_t axes,
                           Bool_t names,
                           Bool_t values,
                           Bool_t errors,
                           Bool_t overflow,
                           Double_t thres = 0,
                           Bool_t print   = false);
      /**
       * extend this histogram by adding artificial overflow/underfow bin, NOTE: works correctly onlyy for histograms
       * with same bin widht
       * @param h
       * @return
       */
      TH1* ExtendToUnderFlowOverFlow(const TH1& h);
      /**
       * set under/overflow bins along given egde
       * @param h histogram
       * @param option - set x,y, z to specify axis, "ov" then fill overlow if "uv"
       * then fill underflow histogram if opciont contains "val" - use value set by
       * value, otherwise copy value from first/last bin. If axis is speficed then all
       * bins along this axis are filed accroding to value specified by user
       * @param value value to fill
       * @return
       */
      void HistogramEdges(TH1* h, TString option = "x+uv", Double_t value = 0);
      /**
       * extend histogram along given axis
       * @param h
       * @param axis
       * @param factor
       */
      void HistogramExtend(TH1* h, Char_t axis = 'x', Double_t factor = 1);
      /**
       * draws square with diagonals
       * @param sample sample histogram used to calculate points
       * @param x center of bin
       * @param y center of bin
       * @param opt if "x" draw square with rectangle if opt="l" draw one diagonal, if "r" draw second diagonal if not specified
       * draws only border
       * @param color - line color
       * @param width- line width
       */
      void
      DrawDiagonalBins(const TH2& sample, Double_t x, Double_t y, TString opt = "x", Color_t color = kBlack, Int_t width = 1);
    }  // namespace Hist
  }  // namespace Std
} /* namespace Hal */

#endif /* HAL_FEATURES_STD_STDHISTEXT_H_ */
