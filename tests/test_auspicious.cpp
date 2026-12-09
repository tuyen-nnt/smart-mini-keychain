#include <cassert>
#include <cstdio>
#include "auspicious.h"
#include "app.h"
using namespace keychain;
namespace cal = keychain::calendar;

static uint64_t epoch(int32_t jdn, unsigned minute) {
  return uint64_t(jdn - 2440588) * 86400 + minute * 60 - 25200;
}
static void press(App& a, uint32_t now, uint32_t held = 100) {
  a.buttonDown(now); a.buttonRelease(held, now + held);
}
int main() {
  App startup; startup.begin(0);
  assert(startup.screen() == Screen::Auspicious && !startup.auspiciousDetails());
  startup.showSync(Screen::Clock, 100);
  startup.showSync(Screen::Weather, 200);
  assert(startup.screen() == Screen::Auspicious);
  startup.touch(300); assert(startup.auspiciousDetails());
  press(startup, 400); assert(startup.screen() == Screen::Pet);
  press(startup, 600); assert(startup.screen() == Screen::Uptime);
  press(startup, 800); assert(startup.screen() == Screen::Timer);
  press(startup, 1000); assert(startup.screen() == Screen::Clock);
  press(startup, 1200); assert(startup.screen() == Screen::Weather);
  press(startup, 1400); assert(startup.screen() == Screen::Game);
  press(startup, 1600); assert(startup.screen() == Screen::Snake);
  assert(!cal::evaluate(0, false).valid);
  assert(!cal::evaluate(UINT64_MAX, true).valid);
  assert(cal::evaluate(4133955599ULL, true).valid);
  assert(!cal::evaluate(4133955600ULL, true).valid);
  assert(cal::evaluate(946659600, true).jdn == 2451545); // 2000-01-01 VN
  const auto known = cal::evaluate(1795194000, true); // 2026-11-21 VN
  assert(known.jdn == 2461366 && known.dayStem == 5 && known.dayBranch == 11);
  const auto date = cal::dateFromJdn(known.jdn);
  assert(date.year == 2026 && date.month == 11 && date.day == 21);
  const auto leap = cal::dateFromJdn(2451604);
  assert(leap.year == 2000 && leap.month == 2 && leap.day == 29);
  const auto century = cal::dateFromJdn(2488129);
  assert(century.year == 2100 && century.month == 3 && century.day == 1);
  const auto end = cal::dateFromJdn(2488434);
  assert(end.year == 2100 && end.month == 12 && end.day == 31);
  assert(cal::branchAt(0) == 0 && cal::branchAt(59) == 0);
  assert(cal::branchAt(60) == 1 && cal::branchAt(179) == 1);
  assert(cal::branchAt(180) == 2 && cal::branchAt(1379) == 11);
  assert(cal::branchAt(1380) == 0 && cal::branchAt(1439) == 0);
  // Independent reference masks from the traditional table, all 12 day branches.
  const char* masks[] = {"110100101100", "001101001011", "110011010010",
                        "101100110100", "001011001101", "010010110011"};
  for (int32_t day = 2461366; day < 2461378; ++day) {
    unsigned count = 0;
    for (unsigned b = 0; b < 12; ++b) {
      assert(cal::isGood(day, b) == (masks[(day+1)%6][b] == '1'));
      count += cal::isGood(day, b);
    }
    assert(count == 6);
    for (unsigned minute = 0; minute < 1440; ++minute) {
      const auto h = cal::evaluate(epoch(day, minute), true);
      assert(h.valid && h.jdn == day && h.minute == minute);
      assert(h.good == (masks[(day+1)%6][h.branch] == '1'));
      assert(h.waitMinutes > 0 && h.waitMinutes <= 1440);
      // Minute-by-minute independent search verifies the FIRST good boundary.
      unsigned expected = minute + 1;
      for (;; ++expected) {
        const unsigned m = expected % 1440;
        const int32_t d = day + expected / 1440;
        if ((m == 0 || m % 120 == 60) && masks[(d+1)%6][((m+60)/120)%12] == '1') break;
      }
      assert(h.waitMinutes == expected - minute);
      assert(h.nextDay == day + int(expected/1440) && h.nextMinute == expected%1440);
    }
  }
  // Leap day, century without leap day, month/year and UTC+7 midnight rollover.
  const int32_t edges[] = {2451603, 2451604, 2451605, 2488128, 2488129, 2461406, 2461407};
  for (int32_t day : edges) {
    const auto before = cal::evaluate(epoch(day, 1439) + 59, true);
    const auto after = cal::evaluate(epoch(day+1, 0), true);
    assert(before.jdn == day && before.minute == 1439 && before.branch == 0);
    assert(after.jdn == day+1 && after.minute == 0 && after.branch == 0);
    assert(after.dayBranch == (before.dayBranch + 1) % 12);
    assert(after.good == cal::isGood(day+1, 0));
  }
  App app; app.begin(0); press(app, 0, 60);
  press(app, 100); press(app, 300); press(app, 1000, 1000); // Start timer.
  press(app, 2100); assert(app.screen() == Screen::Clock);
  press(app, 2300, 1000); assert(app.screen() == Screen::Auspicious);
  assert(app.running() && !app.auspiciousDetails());
  app.touch(3400); assert(app.auspiciousDetails());
  app.tick(33400); assert(!app.displayOn());
  app.touch(33500); assert(app.displayOn() && app.auspiciousDetails());
  app.touch(33600); assert(!app.auspiciousDetails());
  press(app, 33700); assert(app.screen() == Screen::Pet);
  app.showSync(Screen::Clock, 34000); press(app, 34100, 1000);
  press(app, 36000, 3000); assert(app.screen() == Screen::Pet && app.running());
  app.showSync(Screen::Clock, 40000); press(app, 40100, 1000);
  app.tick(62000); assert(app.finished() && app.screen() == Screen::Timer);
  puts("PASS: calendar masks, every minute of 12 day branches, boundaries, next interval, navigation, timer, sleep/wake");
}
