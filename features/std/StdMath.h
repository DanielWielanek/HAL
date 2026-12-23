/*
 * Hal::StdMath.h
 *
 *  Created on: 30-04-2022
 *      Author: Daniel Wielanek
 *		E-mail: daniel.wielanek@gmail.com
 *		Warsaw University of Technology, Faculty of Physics
 */
#ifndef HALSTDMATH_H_
#define HALSTDMATH_H_

#include <TMath.h>
#include <TMatrixD.h>
#include <TVector3.h>
#include <TVectorD.h>
#include <vector>

class TH1;
class TH1D;
class TH2;
namespace Hal {
  namespace Std {
    namespace Math {
      /**
       * calculate the parameters of fuction f(x) = ax^2 + bx +c
       * @param x1
       * @param x2
       * @param x3
       * @param y1
       * @param y2
       * @param y3
       * @param a
       * @param b
       * @param c
       */
      void FitParabola(Double_t x1,
                       Double_t x2,
                       Double_t x3,
                       Double_t y1,
                       Double_t y2,
                       Double_t y3,
                       Double_t& a,
                       Double_t& b,
                       Double_t& c);
      /**
       * calculate the solution of equation f(x) 0= ax^2 + bx + c
       *
       * @param a
       * @param b
       * @param c
       * @param y
       * @param x1 first solution
       * @param y1 second solution
       * @return 0 if no solution 1 if one solution exists, 2 if two solution exists
       */
      Int_t SolveParabola(Double_t a, Double_t b, Double_t c, Double_t& x1, Double_t& x2);
      /**
       * calculate the position of bin when convert from 3D to 1D array
       * @param sizes {nbins x, nbins y ,nbins z)
       * @param binX
       * @param binY
       * @param binZ
       * @param root_number -  use root convention (bins start with 1, fastest changes on X axis, otherwise start from 0 and Z is
       * the fastest axis
       * @return
       */
      Int_t Bin3dToBin1d(std::array<int, 3> sizes, std::array<int, 3> pos, Bool_t root_number = kTRUE);
      /**
       * calculate the position of bin in 3D histogram when convert from 1D array
       * @param sizes {nbins x, nbins y ,nbins z}  note if root_number used it assumed that real number of bins is larger by 2

       * @param bin bin number
       * @param root_number -  use root convention (bins start with 1, fastest changes on X axis, otherwise start from 0 and Z is
       * the fastest axis
       * @return
       */
      std::array<int, 3> Bin1dToBin3d(std::array<int, 3> sizes, Int_t bin, Bool_t root_number = kTRUE);
      /**
       * round given value to the closest step
       * @param areas number of areas
       * @param min lower edge of values
       * @param max higher edge of values
       * @param val value to round
       * @param type '=' round to the nearest, '+' round to the upper edge , '-' round to the lower value in range
       * @return rounded value
       */
      Double_t Discretize(Int_t areas, Double_t min, Double_t max, Double_t val, Char_t type);
      /**
       * return statistical uncertaindy of x operator y as
       * @param operator + - / or *
       * @param x
       * @param y
       * @param dx statisical error of x - take sqrt(x) if negative
       * @param dy statistical error of y - take sqrt(y) if negative
       * @return
       */
      Double_t StatError2Var(Char_t ope, Double_t x, Double_t y, Double_t dx = -1, Double_t dy = -1);
      /**
       * convert position in multidimensional array into position in vertex, to convert from one dim to multidim position use
       * @OneToMultiDimIndex
       * @param size size of array in each dimension
       * @param position position inside of array in each dimension
       * @return position in vertex
       */
      Int_t MultiToOneDimIndex(const std::vector<int>& size, const std::vector<int>& position);
      /**
       * oposite to MultiToOneDimIndex
       * @param size size of array in each dimension
       * @param n position in vector
       * @return position in multidimensional space
       */
      std::vector<int> OneToMultiDimIndex(const std::vector<int>& size, Int_t n);
      /**
       *
       * @param num numerator (dividend)
       * @param den denominator (divisor)
       * @return pair - quotient + reminder
       */
      std::pair<Int_t, Int_t> Division(Int_t num, Int_t div);
      // not so frequely used math
      enum class ENorm { kByRow, kByColumn, kTotal };
      enum class EOrient { kVertical, kHorizontal };
      /**
       * NOTE: sometimes this algo fails to invert matrices, in such case prints warnings
       * @param x
       * @param y
       * @return polynomial fitted to n-points p[0] is const term
       */
      std::vector<Double_t> LagrangeInterpol(const std::vector<Double_t>& x, const std::vector<Double_t>& y);
      /**
       * transform points into chebyshev polynomian
       * @param x - values - first X, second Y
       * @param n - numer of parameter (degree of polynomial = n -1)
       * @param low - lower range
       * @param high - upper range
       * @return
       */
      std::vector<Double_t>
      ChebyshevInterpolation(const std::vector<std::pair<Double_t, Double_t>>& x, Int_t n, Double_t low, Double_t high);
      /**
       * thikonov method to unfold smeared data
       * @param smeared smeared data
       * @param response smearing matrix
       * @param lambda
       * @return
       */
      TMatrixD TikhonovUnfold(const TMatrixD& smeared, const TMatrixD& response, double lambda);
      /**
       * another thikonov method - second derivarative
       * @param smeared smeared data
       * @param response smearing matrix
       * @param lambda
       * @return
       */
      TMatrixD TikhonovUnfold2(const TMatrixD& smeared, const TMatrixD& response, double lambda);
      /**
       * @param byRow normalize by row (sum of row i 1), otherwise normalize by column
       * @param opt - normalization by row/col or by sum of all entries
       * @return normalized matrix by rows or colums
       */
      void NormalizeMatrix(TMatrixD& matrix, ENorm opt = ENorm::kTotal);
      /**
       * convert histogram to math vec - omits under/overflow bins
       * @param h
       * @param underflow - use under/overflow bins also
       * @return
       */
      TMatrixD GetMatrix(const TH1& h, EOrient opt = EOrient::kVertical, Bool_t underflows = kFALSE);
      /**
       * convert histogram into matrix
       * @param h
       * @param swap swap vertical positions if true (not a matrix transposition !)
       * @param underflow - use under/overflow bins also
       * @return
       */
      TMatrixD GetMatrix(const TH2& h, Bool_t swap = kFALSE, Bool_t underflows = kFALSE);
      /**
       * return matrix with 1 on diagonal
       * @param matrix
       * @param rows if true set 1 if row is empty, otherwise check column
       * @return
       */
      void DiagonalOnEmpty(TMatrixD& matrix, ENorm opt = ENorm::kByRow, Double_t epsilon = 1E-12);
      /**
       * invert values on diagonals
       * @param matrix
       */
      void InvertDiagonals(TMatrixD& matrix);
      /**
       * set 0 instead of all NaN
       * @param m
       */
      void RemoveNan(TMatrixD& m);
      /**
       * creates 1-D histogram from TMatrixD
       * @param matrix
       * @param min min range of histogram
       * @param max max range of histogram
       * @param overflow - if true assumes that first and last entries are under/oveflow bins
       * @return
       */
      TH1D* GetHist1D(TMatrixD& matrix, Double_t min, Double_t max, Bool_t overflow = false);
    }  // namespace Math
  }  // namespace Std
}  // namespace Hal
#endif /* HAL_FEATURES_STD_HALSTDMATH_H_ */
