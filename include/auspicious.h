#pragma once
#include <stdint.h>

namespace keychain {
namespace calendar {
// Vietnam civil day changes at 00:00 UTC+7, including within the Ty hour.
struct Hour {
  bool valid = false, good = false;
  int32_t jdn = 0;
  uint16_t minute = 0;
  uint8_t branch = 0, dayBranch = 0, dayStem = 0;
  int32_t nextDay = 0;
  uint16_t nextMinute = 0, waitMinutes = 0;
};
struct Date { int year, month, day; };
Date dateFromJdn(int32_t jdn);
bool isGood(int32_t jdn, uint8_t branch);
uint8_t branchAt(uint16_t minute);
Hour evaluate(uint64_t utc, bool timeValid);
extern const char* const kBranches[12];
extern const char* const kStems[10];
}  // namespace calendar
}  // namespace keychain
