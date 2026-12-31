/*
 * CompressionMap.cxx
 *
 *  Created on: 10 wrz 2022
 *      Author: Daniel Wielanek
 *		E-mail: daniel.wielanek@gmail.com
 *		Warsaw University of Technology, Faculty of Physics
 */
#include "CompressionMap.h"

#include <iostream>

namespace Hal {

  CompressionMap::CompressionMap() : fSize(0), fAllocatedSize(0), fCounter(0) {}

  CompressionMap::CompressionMap(const CompressionMap& other) :
    TObject(other),
    fSize(other.fSize),
    fAllocatedSize(other.fAllocatedSize),
    fCounter(other.fCounter),
    fOldToNewIndex(other.fOldToNewIndex),
    fNewToOldIndex(other.fNewToOldIndex) {
    std::cout << "WARNING COPY MAP" << std::endl;
  }

  void CompressionMap::Reset(Int_t size) {
    if (size > fOldToNewIndex.size()) {
      fOldToNewIndex.resize(size_t(size) * 2);
      fNewToOldIndex.resize(size_t(size) * 2);
    }
    fSize    = size;
    fCounter = 0;
    std::fill_n(fOldToNewIndex.begin(), fSize, -1);
  }

  void CompressionMap::Recalculate() {
    for (int i = 0; i < fSize; i++) {
      if (fOldToNewIndex[i] == 0) {
        fOldToNewIndex[i]        = fCounter;
        fNewToOldIndex[fCounter] = i;
        fCounter++;
      }
    }
  }

  CompressionMap& CompressionMap::operator=(const CompressionMap& other) {
    if (this == &other) return *this;
    fSize          = other.fSize;
    fAllocatedSize = other.fSize;
    fCounter       = other.fCounter;
    fOldToNewIndex = other.fOldToNewIndex;
    fNewToOldIndex = other.fNewToOldIndex;
    return *this;
  }

} /* namespace Hal */
