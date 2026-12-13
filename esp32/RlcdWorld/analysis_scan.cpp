// WORLD.EXE: analysis.cpp compiled a second time as ScanAnalyzer (see analysis_scan.h): its own FFT buffers.
#include "analysis_scan.h"
static_assert(sizeof(ScanAnalyzer) == sizeof(Analyzer), "ScanAnalyzer must have Analyzer's members");
#define Analyzer ScanAnalyzer
#include "analysis.cpp"
