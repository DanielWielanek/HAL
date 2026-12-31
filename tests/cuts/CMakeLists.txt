include("${CMAKE_CURRENT_LIST_DIR}/../HalExtraTests.cmake")
hal_extra_test(cuts Cuts SubCutLimits SameMother DeltaPhiEta)
hal_extra_test(cuts Config CutCopy MonitorCopy MonitorRequests Binning)
