/*
 * SHMath.cxx
 *
 *  Created on: 29 wrz 2026
 *      Author: daniel
 */

#include "ShMath.h"

#include <RtypesCore.h>
#include <TString.h>
#include <cmath>
#include <iostream>

#include "Cout.h"
#include "StdTypes.h"

namespace Hal {

  namespace Sh {

    YlmMath::YlmMath() { InitializeYlms(); }

    YlmMath::~YlmMath() {
      if (fYlms) delete[] fYlms;
    }

    YlmMath::YlmMath(const YlmMath& aYlm) : TObject(aYlm) { InitializeYlms(); }

    YlmMath& YlmMath::operator=(const YlmMath& aYlm) {
      if (this == &aYlm) return *this;
      InitializeYlms();
      return *this;
    }

    std::complex<double> YlmMath::Ceiphi(double phi) const { return std::complex<double>(cos(phi), sin(phi)); }

    double YlmMath::Legendre(int ell, int em, double ctheta) const {
      // Calculate a single Legendre value
      // *** Warning - NOT optimal - calculated all Plms up to L !!!
      double lbuf[66];
      YlmMath::LegendreUpToYlm(ell, ctheta, lbuf);

      return lbuf[fPlmshift[ell] - abs(em)];
    }
    double YlmMath::DeltaJ(double aJot1, double aJot2, double aJot) const {
      if ((aJot1 + aJot2 - aJot) < 0) { return 0; }
      if ((aJot1 - aJot2 + aJot) < 0) { return 0; }
      if ((-aJot1 + aJot2 + aJot) < 0) { return 0; }
      if ((aJot1 + aJot2 + aJot + 1) < 0) { return 0; }
      double res = TMath::Sqrt(1.0 * fFactorials[lrint(aJot1 + aJot2 - aJot)] * fFactorials[lrint(aJot1 - aJot2 + aJot)]
                               * fFactorials[lrint(-aJot1 + aJot2 + aJot)] / fFactorials[lrint(aJot1 + aJot2 + aJot + 1)]);
      return res;
    }

    double YlmMath::ClebschGordan(double aJot1, double aEm1, double aJot2, double aEm2, double aJot, double aEm) const {
      int mint, maxt;
      double cgc = 0.0;
      int titer;
      double coef;

      maxt = lrint(aJot1 + aJot2 - aJot);
      mint = 0;
      if (lrint(aJot1 - aEm1) < maxt) maxt = lrint(aJot1 - aEm1);
      if (lrint(aJot2 + aEm2) < maxt) maxt = lrint(aJot2 + aEm2);
      if (lrint(-(aJot - aJot2 + aEm1)) > mint) mint = lrint(-(aJot - aJot2 + aEm1));
      if (lrint(-(aJot - aJot1 - aEm2)) > mint) mint = lrint(-(aJot - aJot1 - aEm2));

      for (titer = mint; titer <= maxt; titer++) {
        coef = TMath::Power(-1, titer);
        coef *= TMath::Sqrt((2 * aJot + 1) * fFactorials[lrint(aJot1 + aEm1)] * fFactorials[lrint(aJot1 - aEm1)]
                            * fFactorials[lrint(aJot2 + aEm2)] * fFactorials[lrint(aJot2 - aEm2)] * fFactorials[lrint(aJot + aEm)]
                            * fFactorials[lrint(aJot - aEm)]);
        coef /= (fFactorials[titer] * fFactorials[lrint(aJot1 + aJot2 - aJot - titer)] * fFactorials[lrint(aJot1 - aEm1 - titer)]
                 * fFactorials[lrint(aJot2 + aEm2 - titer)] * fFactorials[lrint(aJot - aJot2 + aEm1 + titer)]
                 * fFactorials[lrint(aJot - aJot1 - aEm2 + titer)]);

        cgc += coef;
      }

      cgc *= DeltaJ(aJot1, aJot2, aJot);

      return cgc;
    }

    double YlmMath::WignerSymbol(double aJot1, double aEm1, double aJot2, double aEm2, double aJot, double aEm) const {
      if (lrint(aEm1 + aEm2 + aEm) != 0.0) return 0.0;
      double cge = ClebschGordan(aJot1, aEm1, aJot2, aEm2, aJot, -aEm);
      if (std::lrint(std::abs(aJot1 - aJot2 - aEm)) % 2) cge *= -1.0;
      cge /= sqrt(2 * aJot + 1);

      if (cge == -0.0) cge = 0.0;

      return cge;
    }

    std::complex<double> YlmMath::Ylm(int ell, int m, double theta, double phi) const {
      // Calculate Ylm spherical input
      double ctheta;
      std::complex<double> answer;
      std::complex<double> ci(0.0, 1.0);
      ctheta = cos(theta);
      answer = (fPrefactors[fPrefshift[ell] + m] * Legendre(ell, m, ctheta)) * Ceiphi(m * phi);

      return answer;
    }

    std::complex<double> YlmMath::Ylm(int ell, int m, double x, double y, double z) const {
      // Calculate Ylm cartesian input
      std::complex<double> answer;
      double ctheta, phi;
      double r = sqrt(x * x + y * y + z * z);
      if (r < 1e-10 || fabs(z) < 1e-10)
        ctheta = 0.0;
      else
        ctheta = z / r;
      phi    = atan2(y, x);
      answer = (fPrefactors[fPrefshift[ell] + m] * Legendre(ell, m, ctheta)) * Ceiphi(m * phi);

      return answer;
    }

    double YlmMath::ReYlm(int ell, int m, double theta, double phi) const { return real(Ylm(ell, m, theta, phi)); }

    double YlmMath::ImYlm(int ell, int m, double theta, double phi) const { return imag(Ylm(ell, m, theta, phi)); }

    double YlmMath::ReYlm(int ell, int m, double x, double y, double z) const { return real(Ylm(ell, m, x, y, z)); }

    double YlmMath::ImYlm(int ell, int m, double x, double y, double z) const { return imag(Ylm(ell, m, x, y, z)); }

    void YlmMath::InitializeYlms() {
      // Calculate prefactors for fast Ylm calculation
      if (fYlms) delete[] fYlms;
      fYlms                = nullptr;
      double oneoversqrtpi = 1.0 / TMath::Sqrt(TMath::Pi());


      // l=0 prefactors
      fPrefactors[0] = 0.5 * oneoversqrtpi;

      // l=1 prefactors
      fPrefactors[1] = 0.5 * sqrt(3.0 / 2.0) * oneoversqrtpi;
      fPrefactors[2] = 0.5 * sqrt(3.0) * oneoversqrtpi;
      fPrefactors[3] = -fPrefactors[1];

      // l=2 prefactors
      fPrefactors[4] = 0.25 * sqrt(15.0 / 2.0) * oneoversqrtpi;
      fPrefactors[5] = 0.5 * sqrt(15.0 / 2.0) * oneoversqrtpi;
      fPrefactors[6] = 0.25 * sqrt(5.0) * oneoversqrtpi;
      fPrefactors[7] = -fPrefactors[5];
      fPrefactors[8] = fPrefactors[4];

      // l=3 prefactors
      fPrefactors[9]  = 0.125 * sqrt(35.0) * oneoversqrtpi;
      fPrefactors[10] = 0.25 * sqrt(105.0 / 2.0) * oneoversqrtpi;
      fPrefactors[11] = 0.125 * sqrt(21.0) * oneoversqrtpi;
      fPrefactors[12] = 0.25 * sqrt(7.0) * oneoversqrtpi;
      fPrefactors[13] = -fPrefactors[11];
      fPrefactors[14] = fPrefactors[10];
      fPrefactors[15] = -fPrefactors[9];

      // l=4 prefactors
      fPrefactors[16] = 3.0 / 16.0 * sqrt(35.0 / 2.0) * oneoversqrtpi;
      fPrefactors[17] = 3.0 / 8.0 * sqrt(35.0) * oneoversqrtpi;
      fPrefactors[18] = 3.0 / 8.0 * sqrt(5.0 / 2.0) * oneoversqrtpi;
      fPrefactors[19] = 3.0 / 8.0 * sqrt(5.0) * oneoversqrtpi;
      fPrefactors[20] = 3.0 / 16.0 * oneoversqrtpi;
      fPrefactors[21] = -fPrefactors[19];
      fPrefactors[22] = fPrefactors[18];
      fPrefactors[23] = -fPrefactors[17];
      fPrefactors[24] = fPrefactors[16];

      // l=5 prefactors
      fPrefactors[25] = 3.0 / 32.0 * sqrt(77.0) * oneoversqrtpi;
      fPrefactors[26] = 3.0 / 16.0 * sqrt(385.0 / 2.0) * oneoversqrtpi;
      fPrefactors[27] = 1.0 / 32.0 * sqrt(385.0) * oneoversqrtpi;
      fPrefactors[28] = 1.0 / 8.0 * sqrt(1155.0 / 2.0) * oneoversqrtpi;
      fPrefactors[29] = 1.0 / 16.0 * sqrt(165.0 / 2.0) * oneoversqrtpi;
      fPrefactors[30] = 1.0 / 16.0 * sqrt(11.0) * oneoversqrtpi;  //
      fPrefactors[31] = -fPrefactors[29];
      fPrefactors[32] = fPrefactors[28];
      fPrefactors[33] = -fPrefactors[27];
      fPrefactors[34] = fPrefactors[26];
      fPrefactors[35] = -fPrefactors[25];


      auto prefactor = [](double a, double b, double c, double d = 1) { return a / b * TMath::Sqrt(c / d / TMath::Pi()); };

      // l=6 prefactors (m = -6 ... +6) --- GPT + WIki
      fPrefactors[36] = prefactor(1, 64, 3003, 1);
      fPrefactors[37] = prefactor(3, 32, 1001, 1);
      fPrefactors[38] = prefactor(3, 32, 91, 2);
      fPrefactors[39] = prefactor(1, 32, 1365, 1);
      fPrefactors[40] = prefactor(1, 64, 1365, 1);
      fPrefactors[41] = prefactor(1, 16, 273, 2);
      fPrefactors[42] = prefactor(1, 32, 13, 1);  ///
      fPrefactors[43] = prefactor(-1, 16, 273, 2);
      fPrefactors[44] = prefactor(1, 64, 1365, 1);
      fPrefactors[45] = prefactor(-1, 32, 1365, 1);
      fPrefactors[46] = prefactor(3, 32, 91, 2);
      fPrefactors[47] = prefactor(-3, 32, 1001, 1);
      fPrefactors[48] = prefactor(1, 64, 3003, 1);

      // l=7 prefactors (m = -7 ... +7)
      fPrefactors[49] = prefactor(3, 64, 715, 2);
      fPrefactors[50] = prefactor(3, 64, 5005, 1);
      fPrefactors[51] = prefactor(3, 64, 385, 2);
      fPrefactors[52] = prefactor(3, 32, 385, 2);
      fPrefactors[53] = prefactor(3, 64, 35, 2);
      fPrefactors[54] = prefactor(3, 64, 35, 1);
      fPrefactors[55] = prefactor(1, 64, 105, 2);
      fPrefactors[56] = prefactor(1, 32, 15, 1);  ///
      fPrefactors[57] = prefactor(-1, 64, 105, 2);
      fPrefactors[58] = prefactor(3, 64, 35, 1);
      fPrefactors[59] = prefactor(-3, 64, 35, 2);
      fPrefactors[60] = prefactor(3, 32, 385, 2);
      fPrefactors[61] = prefactor(-3, 64, 385, 2);
      fPrefactors[62] = prefactor(3, 64, 5005, 1);
      fPrefactors[63] = prefactor(-3, 64, 715, 2);

      // l=8 prefactors (m = -8 ... +8)
      fPrefactors[64] = prefactor(3, 256, 12155, 2);
      fPrefactors[65] = prefactor(3, 64, 12155, 2);
      fPrefactors[66] = prefactor(1, 128, 7293, 1);
      fPrefactors[67] = prefactor(3, 64, 17017, 2);
      fPrefactors[68] = prefactor(3, 128, 1309, 2);
      fPrefactors[69] = prefactor(1, 64, 19635, 2);
      fPrefactors[70] = prefactor(3, 128, 595, 1);
      fPrefactors[71] = prefactor(3, 64, 17, 2);
      fPrefactors[72] = prefactor(1, 256, 17, 1);  //
      fPrefactors[73] = prefactor(-3, 64, 17, 2);
      fPrefactors[74] = prefactor(3, 128, 595, 1);
      fPrefactors[75] = prefactor(-1, 64, 19635, 2);
      fPrefactors[76] = prefactor(3, 128, 1309, 2);
      fPrefactors[77] = prefactor(-3, 64, 17017, 2);
      fPrefactors[78] = prefactor(1, 128, 7293, 1);
      fPrefactors[79] = prefactor(-3, 64, 12155, 2);
      fPrefactors[80] = prefactor(3, 256, 12155, 2);

      // l=9 prefactors (m = -9 ... +9)
      fPrefactors[81] = prefactor(1, 512, 230945, 1);
      fPrefactors[82] = prefactor(3, 256, 230945, 2);
      fPrefactors[83] = prefactor(3, 512, 13585, 1);
      fPrefactors[84] = prefactor(1, 128, 40755, 1);
      fPrefactors[85] = prefactor(3, 256, 2717, 1);
      fPrefactors[86] = prefactor(3, 128, 95095, 2);
      fPrefactors[87] = prefactor(1, 256, 21945, 1);
      fPrefactors[88] = prefactor(3, 128, 1045, 1);
      fPrefactors[89] = prefactor(3, 256, 95, 2);
      fPrefactors[90] = prefactor(1, 256, 19, 1);  //
      fPrefactors[91] = prefactor(-3, 256, 95, 2);
      fPrefactors[92] = prefactor(3, 128, 1045, 1);
      fPrefactors[93] = prefactor(-1, 256, 21945, 1);
      fPrefactors[94] = prefactor(3, 128, 95095, 2);
      fPrefactors[95] = prefactor(-3, 256, 2717, 1);
      fPrefactors[96] = prefactor(1, 128, 40755, 1);
      fPrefactors[97] = prefactor(-3, 512, 13585, 1);
      fPrefactors[98] = prefactor(3, 256, 230945, 2);
      fPrefactors[99] = prefactor(-1, 512, 230945, 1);

      // l=10 prefactors (m = -10 ... +10)
      fPrefactors[100] = prefactor(1, 1024, 969969, 1);
      fPrefactors[101] = prefactor(1, 512, 4849845, 1);
      fPrefactors[102] = prefactor(1, 512, 255255, 2);
      fPrefactors[103] = prefactor(3, 512, 85085, 1);
      fPrefactors[104] = prefactor(3, 1024, 5005, 1);
      fPrefactors[105] = prefactor(3, 256, 1001, 1);
      fPrefactors[106] = prefactor(3, 256, 5005, 2);
      fPrefactors[107] = prefactor(3, 256, 5005, 1);
      fPrefactors[108] = prefactor(3, 512, 385, 2);
      fPrefactors[109] = prefactor(1, 256, 1155, 2);
      fPrefactors[110] = prefactor(1, 512, 21, 1);  //
      fPrefactors[111] = prefactor(-1, 256, 1155, 2);
      fPrefactors[112] = prefactor(3, 512, 385, 2);
      fPrefactors[113] = prefactor(-3, 256, 5005, 1);
      fPrefactors[114] = prefactor(3, 256, 5005, 2);
      fPrefactors[115] = prefactor(-3, 256, 1001, 1);
      fPrefactors[116] = prefactor(3, 1024, 5005, 1);
      fPrefactors[117] = prefactor(-3, 512, 85085, 1);
      fPrefactors[118] = prefactor(1, 512, 255255, 2);
      fPrefactors[119] = prefactor(-1, 512, 4849845, 1);
      fPrefactors[120] = prefactor(1, 1024, 969969, 1);


      for (int l = 0; l <= 10; l++) {
        fPrefshift[l] = l * (l + 1);
        fPlmshift[l]  = l * (l + 3) / 2;
      }

      fYlms = new std::complex<double>[121];

      Double_t fac   = 1;
      fFactorials[0] = 1;
      for (int iter = 1; iter < 64; iter++) {
        fac *= iter;
        fFactorials[iter] = fac;
      }
    }

    void YlmMath::LegendreUpToYlm(int lmax, double ctheta, double* lbuf) const {
      // Calculate a set of legendre polynomials up to a given l
      // with spherical input
      double sins[11];
      double coss[11];
      sins[0] = 0.0;
      coss[0] = 1.0;
      sins[1] = sqrt(1. - ctheta * ctheta);
      coss[1] = ctheta;
      for (int iter = 2; iter < 11; iter++) {
        sins[iter] = sins[iter - 1] * sins[1];
        coss[iter] = coss[iter - 1] * coss[1];
      }

      // Legendre polynomials l=0
      lbuf[0] = 1.0;

      // Legendre polynomials l=1
      if (lmax > 0) {
        lbuf[1] = sins[1];
        lbuf[2] = coss[1];
      }

      // Legendre polynomials l=2
      if (lmax > 1) {
        lbuf[3] = sins[2];
        lbuf[4] = sins[1] * coss[1];
        lbuf[5] = 3 * coss[2] - 1;
      }

      // Legendre polynomials l=3
      if (lmax > 2) {
        lbuf[6] = sins[3];
        lbuf[7] = sins[2] * coss[1];
        lbuf[8] = (5 * coss[2] - 1) * sins[1];
        lbuf[9] = 5 * coss[3] - 3 * coss[1];
      }

      // Legendre polynomials l=4
      if (lmax > 3) {
        lbuf[10] = sins[4];
        lbuf[11] = sins[3] * coss[1];
        lbuf[12] = (7 * coss[2] - 1) * sins[2];
        lbuf[13] = (7 * coss[3] - 3 * coss[1]) * sins[1];
        lbuf[14] = 35 * coss[4] - 30 * coss[2] + 3;
      }

      // Legendre polynomials l=5
      if (lmax > 4) {
        lbuf[15] = sins[5];
        lbuf[16] = sins[4] * coss[1];
        lbuf[17] = (9 * coss[2] - 1) * sins[3];
        lbuf[18] = (3 * coss[3] - 1 * coss[1]) * sins[2];
        lbuf[19] = (21 * coss[4] - 14 * coss[2] + 1) * sins[1];
        lbuf[20] = 63 * coss[5] - 70 * coss[3] + 15 * coss[1];
      }

      // vibe coding starts here
      // Legendre polynomials l=6
      if (lmax > 5) {
        lbuf[21] = sins[6];
        lbuf[22] = sins[5] * coss[1];
        lbuf[23] = (11 * coss[2] - 1) * sins[4];
        lbuf[24] = (11 * coss[3] - 3 * coss[1]) * sins[3];
        lbuf[25] = (33 * coss[4] - 18 * coss[2] + 1) * sins[2];
        lbuf[26] = (33 * coss[5] - 30 * coss[3] + 5 * coss[1]) * sins[1];
        lbuf[27] = 231 * coss[6] - 315 * coss[4] + 105 * coss[2] - 5;
      }

      // Legendre polynomials l=7
      if (lmax > 6) {
        lbuf[28] = sins[7];
        lbuf[29] = sins[6] * coss[1];
        lbuf[30] = (13 * coss[2] - 1) * sins[5];
        lbuf[31] = (13 * coss[3] - 3 * coss[1]) * sins[4];
        lbuf[32] = (143 * coss[4] - 66 * coss[2] + 3) * sins[3];
        lbuf[33] = (143 * coss[5] - 110 * coss[3] + 15 * coss[1]) * sins[2];
        lbuf[34] = (429 * coss[6] - 495 * coss[4] + 135 * coss[2] - 5) * sins[1];
        lbuf[35] = 429 * coss[7] - 693 * coss[5] + 315 * coss[3] - 35 * coss[1];
      }

      // Legendre polynomials l=8
      if (lmax > 7) {
        lbuf[36] = sins[8];
        lbuf[37] = sins[7] * coss[1];
        lbuf[38] = (15 * coss[2] - 1) * sins[6];
        lbuf[39] = (5 * coss[3] - coss[1]) * sins[5];
        lbuf[40] = (65 * coss[4] - 26 * coss[2] + 1) * sins[4];
        lbuf[41] = (39 * coss[5] - 26 * coss[3] + 3 * coss[1]) * sins[3];
        lbuf[42] = (143 * coss[6] - 143 * coss[4] + 33 * coss[2] - 1) * sins[2];
        lbuf[43] = (715 * coss[7] - 1001 * coss[5] + 385 * coss[3] - 35 * coss[1]) * sins[1];
        lbuf[44] = 6435 * coss[8] - 12012 * coss[6] + 6930 * coss[4] - 1260 * coss[2] + 35;
      }

      // Legendre polynomials l=9
      if (lmax > 8) {
        lbuf[45] = sins[9];
        lbuf[46] = sins[8] * coss[1];
        lbuf[47] = (17 * coss[2] - 1) * sins[7];
        lbuf[48] = (17 * coss[3] - 3 * coss[1]) * sins[6];
        lbuf[49] = (85 * coss[4] - 30 * coss[2] + 1) * sins[5];
        lbuf[50] = (17 * coss[5] - 10 * coss[3] + coss[1]) * sins[4];
        lbuf[51] = (221 * coss[6] - 195 * coss[4] + 39 * coss[2] - 1) * sins[3];
        lbuf[52] = (221 * coss[7] - 273 * coss[5] + 91 * coss[3] - 7 * coss[1]) * sins[2];
        lbuf[53] = (2431 * coss[8] - 4004 * coss[6] + 2002 * coss[4] - 308 * coss[2] + 7) * sins[1];
        lbuf[54] = 12155 * coss[9] - 25740 * coss[7] + 18018 * coss[5] - 4620 * coss[3] + 315 * coss[1];
      }

      // Legendre polynomials l=10
      if (lmax > 9) {
        lbuf[55] = sins[10];
        lbuf[56] = sins[9] * coss[1];
        lbuf[57] = (19 * coss[2] - 1) * sins[8];
        lbuf[58] = (19 * coss[3] - 3 * coss[1]) * sins[7];
        lbuf[59] = (323 * coss[4] - 102 * coss[2] + 3) * sins[6];
        lbuf[60] = (323 * coss[5] - 170 * coss[3] + 15 * coss[1]) * sins[5];
        lbuf[61] = (323 * coss[6] - 255 * coss[4] + 45 * coss[2] - 1) * sins[4];
        lbuf[62] = (323 * coss[7] - 357 * coss[5] + 105 * coss[3] - 7 * coss[1]) * sins[3];
        lbuf[63] = (4199 * coss[8] - 6188 * coss[6] + 2730 * coss[4] - 364 * coss[2] + 7) * sins[2];
        lbuf[64] = (4199 * coss[9] - 7956 * coss[7] + 4914 * coss[5] - 1092 * coss[3] + 63 * coss[1]) * sins[1];
        lbuf[65] = 46189 * coss[10] - 109395 * coss[8] + 90090 * coss[6] - 30030 * coss[4] + 3465 * coss[2] - 63;
      }
    }

    std::complex<double>* YlmMath::YlmUpToL(int lmax, double x, double y, double z) {
      // Calculate a set of Ylms up to a given l
      // with cartesian input
      double ctheta, phi;

      double r = sqrt(x * x + y * y + z * z);
      if (r < 1e-10 || fabs(z) < 1e-10)
        ctheta = 0.0;
      else
        ctheta = z / r;
      phi = atan2(y, x);

      return YlmUpToL(lmax, ctheta, phi);
    }

    std::complex<double>* YlmMath::YlmUpToL(int lmax, double ctheta, double phi) {
      // Calculate a set of Ylms up to a given l
      // with spherical input
      int lcur = 0;
      double lpol;

      double coss[11];
      double sins[11];

      double lbuf[66];  // was 36 but not used
      LegendreUpToYlm(lmax, ctheta, lbuf);

      for (int iter = 1; iter <= lmax; iter++) {
        coss[iter - 1] = cos(iter * phi);
        sins[iter - 1] = sin(iter * phi);
      }
      fYlms[lcur++] = fPrefactors[0] * lbuf[0] * std::complex<double>(1, 0);

      for (int il = 1; il <= lmax; il++) {
        // First im = 0
        fYlms[lcur + il] = fPrefactors[fPrefshift[il]] * lbuf[fPlmshift[il]] * std::complex<double>(1.0, 0.0);
        // Im != 0
        for (int im = 1; im <= il; im++) {
          lpol                  = lbuf[fPlmshift[il] - im];
          fYlms[lcur + il - im] = fPrefactors[fPrefshift[il] - im] * lpol * std::complex<double>(coss[im - 1], -sins[im - 1]);
          fYlms[lcur + il + im] = fPrefactors[fPrefshift[il] + im] * lpol * std::complex<double>(coss[im - 1], sins[im - 1]);
        }
        lcur += 2 * il + 1;
      }
      return fYlms;
    }

    double YlmMath::GetScale(int l, int m) const { return fPrefactors[fPrefshift[l] + m]; }

  }  // namespace Sh


} /* namespace Hal */
