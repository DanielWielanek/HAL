#pragma once
#include <cmath>
#include <sstream>
#include <stdexcept>
#include <string>

// Unlike assert(), these checks remain active in Release (-DNDEBUG).
inline void Check(bool ok, const char* expr, int line) {
  if (!ok) throw std::runtime_error("line " + std::to_string(line) + ": " + expr);
}
#define CHECK(...) Check(bool((__VA_ARGS__)), #__VA_ARGS__, __LINE__)

inline void Near(double got, double expected, double tol, const char* expr, int line) {
  if (std::isfinite(got) && std::abs(got - expected) <= tol) return;
  std::ostringstream s;
  s.precision(17);
  s << "line " << line << ": " << expr << " got " << got << ", expected " << expected << " +/- " << tol;
  throw std::runtime_error(s.str());
}
#define NEAR(a, b, tol) Near((a), (b), (tol), #a, __LINE__)
