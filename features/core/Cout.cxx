/*
 * HalCout.cpp
 *
 *  Created on: 20-06-2013
 *      Author: Daniel Wielanek
 */

#include "Cout.h"
#include <TRegexp.h>
#include <iostream>
// #ifndef fgLineLength
// #define fgLineLength			100
// #define (fgLineLength-4)		(fgLineLength-4)
// #endif
#if !defined(R__ALPHA) && !defined(R__SOLARIS) && !defined(R__ACC) && !defined(R__FBSD)

#endif
namespace Hal {
  Int_t Cout::fgLineLength       = 100;
  Color_t Cout::fgPrimColor      = kWhite;
  Color_t Cout::fgSecColor       = kGray;
  Cout* Cout::fgInstance         = NULL;
  Hal::EInfo Cout::fgVerboseMode = Hal::EInfo::kInfo;
  void Cout::Database(Int_t no, ...) {
    va_list ap;
    TString begin;
    TString capt;
    TString line;
    va_start(ap, no);
    Int_t wide = (fgLineLength - 2 - no) / no;
    Int_t act_wide;
    Int_t total = 0;
    for (Int_t i = 0; i < no; i++) {
      capt = va_arg(ap, char*);
      // sl = capt.Length();
      line     = " ";
      line     = line + capt;
      act_wide = wide - line.Length();
      for (Int_t j = 0; j < act_wide - 1; j++) {
        line = " " + line;
      }
      total += act_wide;
      if (i < no - 1) line = line + "|";
      begin = begin + line;
    }

    va_end(ap);
    Text(begin, "R");
  }

  void Cout::Database(std::initializer_list<TString> list) {
    auto strings = Hal::Std::Core::GetVector(list);
    Database(strings);
  }

  void Cout::Database(const std::vector<TString>& list, TString alignement) {
    TString begin;
    TString capt;
    TString line;
    Int_t no   = list.size();
    Int_t wide = (fgLineLength - 2 - no) / no;
    Int_t act_wide;
    Int_t total = 0;
    for (unsigned int i = 0; i < list.size(); i++) {
      capt     = list.at(i);
      line     = " ";
      line     = line + capt;
      act_wide = wide - line.Length();
      TString spaces(' ', act_wide - 1);

      if (alignement == "R")
        line = spaces + line;
      else { line = line + spaces; }
      total += act_wide;
      if (i < (unsigned int) (no - 1)) line = line + "|";
      begin = begin + line;
    }
    Text(begin, "R");
  }

  TString Cout::Align(TString word, Int_t lenght, TString alignement) {
    Int_t len     = word.Length();
    Int_t spaceNo = lenght - len;
    TString spaces;
    if (spaceNo > 0) spaces = TString(' ', spaceNo);
    if (alignement == "R") return spaces + word;
    return word + spaces;
  }

  void Cout::Database(const std::vector<TString>& list, std::vector<int> size, TString alignement) {
    if ((list.size() == size.size()) || (list.size() == size.size() + 1)) {  /// draw
      if (size.size() != list.size()) size.push_back(0);
      int sum = 0;
      TString text;
      int listSize = (int) list.size();
      for (int i = 0; i < listSize - 1; i++) {
        TString word = Align(list[i], size[i], alignement);
        sum += word.Length() + 1;
        text = text + word + "|";
      }
      Int_t total_wide = fgLineLength - 4 - sum;
      TString word     = Align(list[list.size() - 1], total_wide, alignement);
      text             = text + word;
      Text(text, "R");
    } else {
      Database(list, alignement);
    }
  }

  void Cout::InStars(TString text, Color_t color) {
    TString Header = "******";
    Header         = Header + text;
    Int_t dlugosc  = Header.Length();
    Int_t spacji   = (fgLineLength - dlugosc);
    Header         = Header + TString('*', spacji);
    if ((Int_t) color == -1) {
      std::cout << Header << std::endl;
    } else {
      std::cout << GetColor(color) << Header << GetDisableColor() << std::endl;
    }
  }

  void Cout::Text(TString text, TString option, Color_t color) {
    if (text.Length() <= fgLineLength - 4) {
      if (option == "M") {
        Int_t dlugosc = text.Length();
        Int_t spacji  = (fgLineLength - 2 - dlugosc) / 2;
        for (Int_t i = 0; i < spacji; i++) {
          text = " " + text;
        }
        for (Int_t i = 0; i < spacji; i++) {
          text = text + " ";
        }
        if (dlugosc % 2 == 1) {
          text = text + " ";
          text = text + "*";
        } else {
          text = text + "*";
        }
        text = "*" + text;

      } else if (option == "L") {
        Int_t dlugosc = text.Length();
        text          = "* " + text;
        for (Int_t i = 0; i < fgLineLength - 3 - dlugosc; i++) {
          text = text + " ";
        }
        text = text + "*";
      }
      if (option == "R") {
        Int_t dlugosc = text.Length();
        text          = text + " *";
        for (Int_t i = 0; i < fgLineLength - 3 - dlugosc; i++) {
          text = " " + text;
        }
        text = "*" + text;
      }

      if ((Int_t) color == -1)
        std::cout << text << std::endl;
      else { std::cout << GetColor(color) << text << GetDisableColor() << std::endl; }
    } else {
      Int_t zz = (Int_t) text.Length() / (fgLineLength - 4);
      for (Int_t i = 0; i < zz; i++) {
        Int_t beg    = i * (fgLineLength - 4);
        Int_t end    = (fgLineLength - 4);
        TString temp = TString(text(beg, end));
        Text(temp, option, color);
      }
      if (zz * (fgLineLength - 4) < text.Length()) {
        Int_t beg    = zz * (fgLineLength - 4);
        Int_t end    = text.Length() - zz * (fgLineLength - 4);
        TString temp = TString(text(beg, end));
        Text(temp, option, color);
      }
    }
  }

  void Cout::Stars(Color_t color) {
    TString starline;
    for (Int_t i = 0; i < fgLineLength; i++) {
      starline = starline + "*";
    }
    if ((Int_t) color == -1) {
      std::cout << starline << std::endl;
    } else {
      std::cout << GetColor(color) << starline << GetDisableColor() << std::endl;
    }
  }

  void Cout::PrintError(TString error) {
    InStars("ERROR", kRed);
    if (error.Length() < (fgLineLength - 4)) {
      Text(error, "L", kRed);
    } else {
      Int_t zz = (Int_t) error.Length() / ((fgLineLength - 4));
      for (Int_t i = 0; i < zz; i++) {
        Int_t beg    = i * (fgLineLength - 4);
        Int_t end    = (fgLineLength - 4);
        TString temp = TString(error(beg, end));
        Text(temp, "L", kRed);
      }
      if (zz * (fgLineLength - 4) < error.Length()) {
        Int_t beg    = zz * (fgLineLength - 4);
        Int_t end    = error.Length() - zz * (fgLineLength - 4);
        TString temp = TString(error(beg, end));
        Text(temp, "L", kRed);
      }
    }
    Stars(kRed);
    exit(0);
  }

  void Cout::PrintWarning(TString warning) {
    InStars("WARNING", kOrange);
    if (warning.Length() < fgLineLength - 10) {
      Text(warning, "L", kOrange);
    } else {
      Int_t zz = (Int_t) warning.Length() / ((fgLineLength - 4));
      for (Int_t i = 0; i < zz; i++) {
        Int_t beg    = i * (fgLineLength - 4);
        Int_t end    = (fgLineLength - 4);
        TString temp = TString(warning(beg, end));
        Text(temp, "L", kOrange);
      }
      if (zz * (fgLineLength - 4) < warning.Length()) {
        Int_t beg    = zz * (fgLineLength - 4);
        Int_t end    = warning.Length() - zz * (fgLineLength - 4);
        TString temp = TString(warning(beg, end));
        Text(temp, "L", kOrange);
      }
    }
    Stars(kOrange);
  }

  void Cout::Empty(Color_t color) {
    // TString empline;
    // empline="*";
    TString empline(' ', fgLineLength - 2);
    empline = "*" + empline;
    if ((Int_t) color == -1) {
      std::cout << empline << std::endl;
    } else {
      std::cout << GetColor(color) << empline << std::endl;
    }
  }

  void Cout::Percent(Double_t actual, Double_t total) {
    // EnableColor(kViolet);
    double ratio = actual / total;
    // printf("%4d%% ", (int)(ratio*100) );
    // printf("\n\033[F\033[J");
    std::cout << GetColor(kViolet) << Form("%4d%% ", (int) (ratio * 100)) << Form("\n\033[F\033[J") << GetDisableColor()
              << std::endl;
    // DisableColor();
  }

  void Cout::ProgressBar(Double_t actual, Double_t total) {
    // Only update r times.
    //   if ( 100 % ((Int_t)total/93) != 0 ) return;
    // Calculuate the ratio of complete-to-incomplete.
    double ratio = actual / total;
    int c        = ratio * (fgLineLength - 7);
    // Show the percentage complete.
    GetColor(kBlue);
    printf("%3d%% [", (int) (ratio * 100));
    // Show the load bar.
    for (int x = 0; x < c; x++)
      printf("=");
    for (int x = c; x < fgLineLength - 7; x++)
      printf(" ");
    // ANSI Control codes to go back to the
    // previous line and clear it.
    printf("]\n\033[F\033[J");
    GetDisableColor();
  }

  void Cout::DebugInfo(Int_t i) {
    Cout::Stars(kViolet);
    Cout::Text(Hal::Std::String::RoundToString(i), "L", kViolet);
    Cout::Stars(kViolet);
  }

  void Cout::DebugInfo(TString filename, Int_t i) {
    Cout::Stars(kViolet);
    Cout::Text(Form("%s %i", filename.Data(), i), "L", kViolet);
    Cout::Stars(kViolet);
  }

  TString Cout::GetDisableColor() {
#ifdef __linux__
    return ("\e[0;0m");
#endif
    return " ";
  }

  TString Cout::GetColor(Color_t Color) {
#ifdef __linux__
    switch (Color) {
      case kGray: {
        return ("\033[0;30m");
      } break;
      case kRed: {
        return ("\033[0;31m");
      } break;
      case kOrange: {
        return ("\033[0;33m");
      } break;
      case kYellow: {
        return ("\033[0;33m");
      } break;
      case kBlue: {
        return ("\033[0;34m");
      } break;
      case kCyan: {
        return ("\033[0;36m");
      } break;
      case kWhite: {
        return ("\033[0;37m");
      } break;
      case kGreen: {
        return ("\033[0;32m");
      } break;
      case kViolet: {
        return ("\033[0;35m");
      } break;
      default: break;
    }
#endif
    return "";
  }

  TString Cout::MergeStrings(Int_t no, ...) {
    va_list ap;
    TString begin;
    TString capt;
    va_start(ap, no);
    for (Int_t i = 0; i < no; i++) {
      capt  = va_arg(ap, char*);
      begin = begin + capt;
    }
    va_end(ap);
    return begin;
  }

  void Cout::ShiftDatabase(Int_t shift, Int_t no, ...) {
    va_list ap;
    TString begin;
    TString capt;
    TString line;
    va_start(ap, no);
    Int_t wide = (fgLineLength - shift - 1 - 2 - no) / no;
    Int_t sl, act_wide;
    Int_t total = 0;
    line        = Cout::GetShift(shift);
    for (Int_t i = 0; i < no; i++) {
      capt     = va_arg(ap, char*);
      sl       = capt.Length();
      line     = " ";
      line     = line + capt;
      act_wide = wide - sl;
      for (Int_t j = 0; j < act_wide - 1; j++) {
        line = " " + line;
      }
      total += act_wide;
      if (i < no - 1) line = line + "|";
      begin = begin + line;
    }

    va_end(ap);
    Cout::ShiftText(shift, begin, "R", -1);
  }

  void Cout::InStars(Int_t shift, TString text, Color_t color) {
    text = Cout::GetShift(shift) + text;
    Cout::InStars(text, color);
  }

  void Cout::ShiftText(Int_t shift, TString text, TString option, Color_t color) {
    text = GetShift(shift) + text;
    Cout::Text(text, option, color);
  }

  void Cout::ShiftInStars(Int_t shift, TString text, Color_t color) {
    text = text + GetShift(shift);
    InStars(text, color);
  }

  TString Cout::GetShift(Int_t i) {
    TString val = "";
    for (int j = 0; j < i; j++) {
      val += "-";
    }
    return val;
  }

  void Cout::SetVerboseMode(Hal::EInfo verbose) { fgVerboseMode = verbose; }

  void Cout::PrintInfo(TString text, Hal::EInfo status) {
    if (status < fgVerboseMode) { return; }
    switch (status) {
      case Hal::EInfo::kDebugInfo: FailSucced(text, "DEBUG   ", kBlue); break;
      case Hal::EInfo::kInfo: FailSucced(text, "INFO    ", kCyan); break;
      case Hal::EInfo::kLowWarning: FailSucced(text, "WARNING ", kOrange); break;
      case Hal::EInfo::kWarning: PrintWarning(text); break;
      case Hal::EInfo::kError: FailSucced(text, "ERROR   ", kRed); break;
      case Hal::EInfo::kCriticalError: PrintError(text); break;
    }
  }

  void Cout::FailSucced(TString value, TString flag, Color_t color) {
    auto words        = Hal::Std::String::SmartTextSplit(value, fgLineLength - flag.Length() - 6, kTRUE, kFALSE);
    TString emptyFlag = TString(' ', flag.Length());
    Color_t mainColor = fgPrimColor;
    if (flag.Contains("DEBUG")) mainColor = fgSecColor;
    std::cout << GetColor(mainColor);
    for (unsigned int i = 0; i < words.size(); i++) {
      std::cout << "* " << words[i];
      if (i == 0) {
        std::cout << "[" << GetColor(color) << flag << GetColor(mainColor) << "] *" << std::endl;
      } else {
        std::cout << " " << emptyFlag << "  *" << std::endl;
      }
    }
    std::cout << GetDisableColor();
  }

  Cout::Cout() {
    if (fgInstance) {
      PrintWarning("Instance of HalCout exist");
    } else {
      fgInstance = this;
    }
  }

  Cout* Cout::Instance() {
    if (fgInstance == NULL) { fgInstance = new Cout(); }
    return fgInstance;
  }

  Cout::~Cout() {}

  void Cout::PrintLineFileInfo(TString file, Int_t line, TString text, Hal::EInfo flag) {
    auto Colored = [](TString str, Color_t col) {
      TString res = Hal::Cout::GetColor(fgPrimColor) + "[" + Hal::Cout::GetDisableColor();
      res         = res + Hal::Cout::GetColor(col);
      res         = res + str;
      res         = res + Hal::Cout::GetColor(fgPrimColor);
      res         = res + "] ";
      res         = res + Hal::Cout::GetDisableColor();
      return res;
    };
    if (flag < fgVerboseMode) return;
    auto vec         = Hal::Std::String::ExplodeString(file, '/');
    TString filename = vec[vec.size() - 1];
    TString dDot     = "../";
    if (vec.size() > 2) { filename = dDot + vec[vec.size() - 2] + "/" + filename; }
    TString helpText = "";
    Color_t helpCol  = fgPrimColor;
    switch (flag) {
      case Hal::EInfo::kDebugInfo: {
        helpText = "DEBUG   ";
        helpCol  = kBlue;
      } break;
      case Hal::EInfo::kInfo: {
        helpText = "INFO    ";
        helpCol  = kCyan;
      } break;
      case Hal::EInfo::kLowWarning: {
        helpText = "LOW WARN";
        helpCol  = kOrange;
      } break;
      case Hal::EInfo::kWarning: {
        helpText = "WARNING ";
        helpCol  = kOrange;
      } break;
      case Hal::EInfo::kError: {
        helpText = "ERROR   ";
        helpCol  = kRed;
      } break;
      case Hal::EInfo::kCriticalError: {
        helpText = "CRIT ERR";
        helpCol  = kRed;
      } break;
    }
    TString colEn  = Hal::Cout::GetColor(fgPrimColor);
    TString colRed = Hal::Cout::GetColor(fgPrimColor);
    TString colDis = Hal::Cout::GetDisableColor();
    TString open   = colEn + "[" + colDis;
    TString close  = colEn + "]" + colDis;

    while (filename.Length() < 78) {
      filename = filename + " ";
    }


    TString fileinfo = Form("[%8i][%s]", line, filename.Data());
    fileinfo.ReplaceAll("[", open);
    fileinfo.ReplaceAll("]", close);
    std::cout << fileinfo << std::endl;
    std::cout << Colored(helpText, helpCol) << text << std::endl;
  }

}  // namespace Hal
