#include "auspicious.h"

namespace keychain {
namespace calendar {
const char* const kBranches[] = {
    "TY", "SUU", "DAN", "MAO", "THIN", "TI",
    "NGO", "MUI", "THAN", "DAU", "TUAT", "HOI"};
const char* const kStems[] = {
    "GIAP", "AT", "BINH", "DINH", "MAU", "KY", "CANH", "TAN", "NHAM", "QUY"};
// Traditional hour table cross-checked against GIO_HD / getGioHoangDao:
// https://github.com/ichuot/jquery-amlich/blob/master/src/jquery.amlich.js
// Each row lists six good branches; rows repeat every six day branches.
static const uint8_t kGood[6][6] = {
    {0, 1, 3, 6, 8, 9}, {2, 3, 5, 8, 10, 11}, {0, 1, 4, 5, 7, 10},
    {0, 2, 3, 6, 7, 9}, {2, 4, 5, 8, 9, 11}, {1, 4, 6, 7, 10, 11}};
bool isGood(int32_t jdn, uint8_t branch) {
  if (jdn < 0 || branch >= 12) return false;
  for (uint8_t b : kGood[(jdn + 1) % 6])
    if (b == branch) return true;
  return false;
}
uint8_t branchAt(uint16_t minute) { return ((minute + 60) / 120) % 12; }
Date dateFromJdn(int32_t jdn) {
  // Integer Gregorian conversion also works beyond 32-bit time_t (2038).
  const int32_t a = jdn + 32044;
  const int32_t b = (4 * a + 3) / 146097;
  const int32_t c = a - (146097 * b) / 4;
  const int32_t d = (4 * c + 3) / 1461;
  const int32_t e = c - (1461 * d) / 4;
  const int32_t m = (5 * e + 2) / 153;
  return {int(100 * b + d - 4800 + m / 10), int(m + 3 - 12 * (m / 10)),
          int(e - (153 * m + 2) / 5 + 1)};
}
Hour evaluate(uint64_t utc, bool timeValid) {
  Hour h;
  // Keep date conversion and the documented Gregorian range bounded.
  if (!timeValid || utc > 4133955599ULL) return h;
  const uint64_t local = utc + 7 * 3600;
  h.jdn = int32_t(local / 86400) + 2440588;
  if (h.jdn > 2488434) return h;  // 2100-12-31
  h.valid = true;
  h.minute = (local % 86400) / 60;
  h.branch = branchAt(h.minute);
  h.dayBranch = (h.jdn + 1) % 12;
  h.dayStem = (h.jdn + 9) % 10;
  h.good = isGood(h.jdn, h.branch);
  // Find the next good interval START, also when currently in a good hour.
  // Midnight can begin a new interval because the day table changes there.
  for (uint16_t delta = 1; delta <= 2880; ++delta) {
    const uint16_t total = h.minute + delta;
    const uint16_t minute = total % 1440;
    if (minute != 0 && minute % 120 != 60) continue;
    const int32_t day = h.jdn + total / 1440;
    if (isGood(day, branchAt(minute))) {
      h.nextDay = day;
      h.nextMinute = minute;
      h.waitMinutes = delta;
      break;
    }
  }
  return h;
}
}  // namespace calendar
}  // namespace keychain
