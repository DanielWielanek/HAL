/*
 * FemtoSHCF.h
 *
 *  Created on: 28 kwi 2016
 *      Author: Daniel Wielanek
 *		E-mail: daniel.wielanek@gmail.com
 *		Warsaw University of Technology, Faculty of Physics
 */
#ifndef HALFEMTOSHCF_H_
#define HALFEMTOSHCF_H_

#include "FemtoConst.h"

#include <initializer_list>

#include "Array.h"
#include "DividedHisto.h"
#include "ShMath.h"
#include "Style.h"

#include <TMath.h>
#include <TString.h>
#include <complex>

/**
 * note I blocked in FemtoSolver filling the CovNum matrix
 */

namespace Hal {
  class CorrFitBaseFunc;
  class FemtoSHSlice;
  class FemtoYlmSolver;
  class FemtoCFPainter;

  /**
   * class for storing sphercial harmonics correlation functions
   */
  class FemtoSHCF : public DividedHisto1D {
    friend class CorrFitBaseFunc;
    friend class FemtoSerializationInterfaceSH;
    friend class FemtoSHSlice;
    friend class FemtoYlmSolver;
    friend class FemtoSHCFPainter;
    const Int_t fMaxJM;
    TH1D** fNumReal = {nullptr};  //[fMaxJM] Real parts of Ylm components of the numerator
    TH1D** fNumImag = {nullptr};  // [fMaxJM]Imaginary parts of Ylm components of the numerator
    TH1D** fDenReal = {nullptr};  //[fMaxJM] Real parts of Ylm components of the denominator
    TH1D** fDenImag = {nullptr};  //[fMaxJM] Imaginary parts of Ylm components of the denominator
    Femto::EKinematics fFrame;

    TH1D** fCFReal = {nullptr};  //[fMaxJM] real CF's
    TH1D** fCFImag = {nullptr};  //[fMaxJM] img CF's
    Array_3<Double_t> fCovNum;
    Array_3<Double_t> fCovDen;
    Array_3<Double_t> fCovCf;
    Double_t fNormPurity;      //
    Double_t fNormRadius;      //
    Double_t fNormBohr;        //
    TH3D* fCfcov = {nullptr};  //
    Sh::Indexes fLmVals;
    Sh::YlmMath fLmMath;  //!
    Bool_t fColzSet     = {kFALSE};
    Color_t fColRe      = {kBlue};
    Color_t fColIm      = {kRed};
    Int_t fDisableRecal = {0};  // disable recalc true if greater than zero

    Double_t Sqr(Double_t val1, Double_t val2) const;
    TH1D* Histo(int ilm, int em, Option_t* opt, Double_t scale) const;
    void PackCfcCovariance();
    void UnpackCovariances() {};
    /**
     * return histogram
     * @param el l
     * @param em m
     * @param norm if norm = true return normalized
     * @param opt can be "im" or "re"
     * @return
     */
    TH1D* GetHisto(int el, int em, Bool_t norm, Option_t* opt = "") const;

  protected:
    /**
     *
     * @return max JM
     */
    Int_t GetMaxJM() const { return fMaxJM; };
    /**
     * fast adding histograms without recalculation of CF's
     * @param obj
     */
    virtual void FastAdd(const FemtoSHCF* obj);
    virtual void ApplyStyle(const Hal::HistoStyle& h);
    virtual void MakePainter(TString option = "");

  public:
    /** default constructor for streamer
     */
    FemtoSHCF();
    /**
     *
     * @param name name o f histogram
     * @param maxL maximal L
     * @param bins number of bin in each expression term
     * @param min minimal value of histogram
     * @param max maxima value of histogram
     * @param kinematics kinametics
     */
    FemtoSHCF(TString name, Int_t maxL, Int_t bins, Double_t min, Double_t max, Femto::EKinematics kinematics);
    /**
     * copy constructor
     * @param other
     */
    FemtoSHCF(const FemtoSHCF& other);
    /**
     * another copy constructor but with cut on lmax
     * @param other
     * @param lMaxCut
     */
    FemtoSHCF(const FemtoSHCF& other, Int_t lMax);
    void SetCFColz(Color_t re, Color_t im) {
      fColRe   = re;
      fColIm   = im;
      fColzSet = kTRUE;
    }
    void AddScaled(const Hal::DividedHisto1D& other, Double_t scale = 1.0);
    virtual void FillNumObj(TObject* obj);
    virtual void FillDenObj(TObject* obj);
    Sh::Indexes GetYlmIndexes() const { return fLmVals; }
    /**
     * primitive constructor to conver angular Femto3DCF into SH CF
     * @param cf
     * @param maxL
     */
    /* TODO implenet this function in proper way
     FemtoSHCF(Femto3DCF *cf, Int_t maxL=3);
     */
    /**
     * add comment to this object
     * @param comment
     */
    void SetComment(TString comment) { fComment = comment; };
    /**
     * set norm purity
     * @param purity
     */
    void SetNormPurity(Double_t purity) { fNormPurity = purity; }
    /**
     * set norm radius
     * @param radius
     */
    void SetNormRadius(Double_t radius) { fNormRadius = radius; };
    /**
     * set bohr radius for normalization
     * @param bohr
     */
    void SettNormBohr(Double_t bohr) { fNormBohr = bohr; };
    /**
     * @param label
     */
    /**
     * add label to this object
     * @param label
     */
    void AddLabel(TString label);
    /**
     * recalculate correlation function, should be used if numerator/denominator
     * was changed
     * @param number of bin to debu i negative do not debug
     * @param sumw - use GetEffective entries when calculate the number of entries
     * @param forced_scale - set normalization to 1
     * use for ROCO method
     */
    void RecalculateCF(Int_t debugBin = -1, Bool_t suwm = kFALSE, Bool_t forced_scale = kFALSE);
    /**
     * add real numerators
     * @param histograms array of numerators
     * @param clone if true then copy of histograms is made, otherwise only
     * pointer is copied
     */
    void SetNumRe(TH1D** histograms, Bool_t clone = kTRUE);
    /**
     * add imaginary numerators
     * @param histograms array of numerators
     * @param clone if true then copy of histograms is made, otherwise only
     * pointer is copied
     */
    void SetNumIm(TH1D** histograms, Bool_t clone = kTRUE);
    /**
     * add real denominators
     * @param histograms array of numerators
     * @param clone if true then copy of histograms is made, otherwise only
     * pointer is copied
     */
    void SetDenRe(TH1D** histograms, Bool_t clone = kTRUE);
    /**
     * add imaginary denominators
     * @param histograms array of numerators
     * @param clone if true then copy of histograms is made, otherwise only
     * pointer is copied
     */
    void SetDenIm(TH1D** histograms, Bool_t clone = kTRUE);
    /**
     * see @see #Hal::Options
     * @param option of drawing, additional options (to divided histo):
     * options:
     * fit - draw optimized to fit (no numerators, no denominators)
     * cf - draw CF (no numerators, no denominators)
     * sep - draw separate imaginary/real parts
     * short - draw without multiplying imaginary/real parts
     * arrays:
     * y - note in this case following convention is used:
     * first two y describe min-max on Y axis of C00
     * next two y describe min-max on Y axis of other components
     */
    void Draw(Option_t* opt = "");
    /**
     * normalize by using normalization algorithm for given histogram
     * @param el L
     * @param em M
     * @param opt specifiy with histogram should be used - real "re" or imaginary
     * "im"
     */
    void NormalizeBy(int el, int em, Option_t* opt = "re");
    /**
     * set scale
     * @param scale
     */
    void SetScale(Double_t scale) { fScale = scale; };
    /**
     * used to browser this class
     * @param b
     */
    void Browse(TBrowser* b);
    /**
     * fit this function
     */
    void Fit(CorrFitBaseFunc* fit);
    /**
     * make "dummy fit" (allows to draw function)
     * does not perform any fit
     * @param fit
     */
    void FitDummy(CorrFitBaseFunc* fit);
    /**
     * fast direct acess to real CF
     * @param pos
     * @return
     */
    TH1D* GetRawCFRe(int pos) const { return fCFReal[pos]; };
    /**
     * fast direct acess to real CF
     * @param pos
     * @return
     */
    TH1D* GetRawCFIm(int pos) const { return fCFImag[pos]; };
    /**
     * return histogram
     * @param flag "num" for numerator, "den" for denominator, "re" - real, "im" imag
     * @param el
     * @param em
     * @return
     */
    TH1D* GetTHDByFlag(TString flag, int el, int em) const;
    /**
     * return computed correlation function
     * @param el
     * @param em
     * @return
     */
    TH1D* GetCFRe(int el, int em) const;
    /**
     *
     * @param el
     * @param em
     * @return computed correlation function
     */
    TH1D* GetCFIm(int el, int em) const;
    /**
     *
     * @param el L
     * @param em M
     * @return real numerator with given index
     */
    TH1D* GetNumRe(int el, int em) const;
    /**
     *
     * @param el L
     * @param em M
     * @return imaginary numerator with given index
     */
    TH1D* GetNumIm(int el, int em) const;
    /**
     *
     * @param el L
     * @param em M
     * @return real denominator with given index
     */
    TH1D* GetDenRe(int el, int em) const;
    /**
     *
     * @param el L
     * @param em M
     * @return imaginary denominator with given index
     */
    TH1D* GetDenIm(int el, int em) const;
    /**
     *
     * @return covariance matrix for correlation function
     */
    TH3D* GetCovCF() const;
    /**
     *
     * @param opt option used to get tesseral harmonics
     * @return R if true return function with "normalization to zero"
     */
    TH1D* GetCubic(Option_t* opt, Bool_t R = kFALSE) const;
    Femto::EKinematics GetFrame() const { return fFrame; }
    /**
     *
     * @return L
     */
    Int_t GetLMax() const { return TMath::Sqrt(fMaxJM - 1); };
    void Rebin(Int_t ngroup, Option_t* opt = "");
    TH2D* GetMaskDraw() const;
    Array_1<Float_t>* ExportToFlatNum() const;
    void ExportIntoToFlatNum(Array_1<Float_t>* output) const;
    void ExportIntoToFlatNumValkyria(Array_1<Float_t>* output) const;
    /**
     * import into this CF a flat array
     * @param array
     * @param bin
     */
    virtual void ImportSlice(Array_1<Float_t>* array, Int_t bin);
    virtual void Add(const Object* pack);
    virtual Long64_t Merge(TCollection* collection);
    void MakeDummyCov();
    /**
     * disables recalcuation
     * @param if true - recalculation of CF is disabld when called Recalculate
     */
    void DisableRecalc(Bool_t disable);
    [[nodiscard]] Array_3<Double_t>& GetCovNum() { return fCovNum; }
    [[nodiscard]] Array_3<Double_t>& GetCovDen() { return fCovDen; }
    virtual TString HTMLExtract(Int_t counter = 0, TString dir = " ") const;
    virtual TObject* GetSpecial(TString opt) const;
    virtual ~FemtoSHCF();
    ClassDef(FemtoSHCF, 7)
  };
}  // namespace Hal
#endif /* HALFEMTOSHCF_H_ */
