// Custom tariff ("Electricity tariff" / "Gas tariff" set to Custom ...): the tap prices the meter's kWh itself
// instead of using the meter's cost figures. For suppliers that bill a time-of-use tariff but never load it
// onto the meter (some EV tariffs), or to correct wrong prices on the meter.
// Plain helpers only: the running figures live in restored globals in the YAML (see the custom_update script).
#pragma once
#include <algorithm>

// Is minute-of-day m (0-1439) inside [start, end)? The window wraps past midnight when start > end
// (e.g. 23:00-06:00). start == end = no window.
static inline bool trio_in_window(int m, int start, int end) {
  if (start == end || m < 0) return false;
  return start < end ? (m >= start && m < end) : (m >= start || m < end);
}

// Unit rate in force at minute-of-day m. mode: 1 = custom single rate, 2 = custom time-of-use
// (off-peak rate inside the window, unit rate outside). m < 0 (clock not set) = unit rate.
static inline double trio_custom_rate(int mode, double unit, double offpeak, int m, int start, int end) {
  return (mode == 2 && trio_in_window(m, start, end)) ? offpeak : unit;
}

static inline int trio_days_in_month(int month, int year) {
  static const int d[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (month == 2 && ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)) return 29;
  return (month >= 1 && month <= 12) ? d[month - 1] : 31;
}

// Price a new meter reading (running kWh total): returns (kwh - last) x rate and moves `last` on.
// First reading (last < 0) or a reading that went backwards (meter replaced) just sets the baseline.
// A jump of 50 kWh or more between two readings is not priced (corrupt value; the meter filter should stop it).
static inline double trio_custom_price(double kwh, double rate, double &last) {
  if (last < 0 || kwh < last) { last = kwh; return 0; }
  double d = kwh - last;
  last = kwh;
  return d < 50 ? d * rate : 0;
}

// Midnight for the custom figures. stamp = year*1000 + day_of_year of "now"; day = the stamp the figures belong
// to (0 = not set yet: just adopt today's). On a new day: yesterday = the finished day's cost; the new day
// (and each missed day, if the tap was off over midnight) adds its standing charge to the running total;
// "this week" restarts on Monday, "this month" on the 1st, "bill to date" on bill_day (1-31: that day of the
// month, or the last day in shorter months). wday: 1 = Sunday ... 7 = Saturday (ESPTime).
// Returns true on a new day.
static inline bool trio_custom_rollover(int stamp, int year, int month, int mday, int wday, int bill_day, double standing,
                                     int &day, double &today, double &week, double &month_c, double &bill,
                                     double &total, double &yesterday) {
  if (stamp <= 0) return false;                 // clock not set
  if (day <= 0) { day = stamp; return false; }
  if (stamp == day) return false;
  int missed = (stamp / 1000 == day / 1000 && stamp > day) ? stamp - day : 1;   // days since the last one (1 over New Year)
  yesterday = today;
  double add = standing * missed;               // one standing charge per new day
  total += add;
  today = standing;
  // restart a period if its start day fell within the days just begun
  int since_monday = (wday + 5) % 7;            // Mon 0, Tue 1 ... Sun 6
  int b = std::max(bill_day, 1);
  int bd = std::min(b, trio_days_in_month(month, year));                  // this month's bill day
  int prev_month = month == 1 ? 12 : month - 1, prev_year = month == 1 ? year - 1 : year;
  int prev_len = trio_days_in_month(prev_month, prev_year);
  int since_bill = mday >= bd ? mday - bd : mday + prev_len - std::min(b, prev_len);
  week    = missed > since_monday ? standing : week + add;
  month_c = missed >= mday        ? standing : month_c + add;
  bill    = missed > since_bill   ? standing : bill + add;
  day = stamp;
  return true;
}
