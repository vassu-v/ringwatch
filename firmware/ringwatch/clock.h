// Clock helpers. The system clock always runs in UTC; the timezone is applied on top,
// so a phone sync (UTC + timezone) and a manual "set 9:17" both stay correct.
#pragma once
#include <time.h>
#include <sys/time.h>
#include <stdlib.h>
#include <stdio.h>
#include <esp_attr.h>

// RTC_DATA_ATTR = kept through deep sleep (the time itself also survives deep sleep).
RTC_DATA_ATTR static int tzMinutes = 330;   // IST (UTC+5:30) until the phone tells us otherwise

static void applyTz(int tzMin) {
  tzMinutes = tzMin;
  char buf[24];
  int a = abs(tzMin);
  // POSIX TZ strings have the sign inverted: UTC+5:30 is written "UTC-5:30".
  snprintf(buf, sizeof buf, "UTC%c%d:%02d", tzMin >= 0 ? '-' : '+', a / 60, a % 60);
  setenv("TZ", buf, 1);
  tzset();
}

static void setUtc(time_t utc) {
  struct timeval tv = { utc, 0 };
  settimeofday(&tv, nullptr);
}

// Sets the local time of day (the date doesn't matter for the face).
static void setLocalHM(int h, int m) {
  long utc = ((h * 3600L + m * 60L - tzMinutes * 60L) % 86400 + 86400) % 86400;
  setUtc((time_t)utc);
}

static void addMinutes(int d) { setUtc(time(nullptr) + d * 60L); }

static void localHM(int &h, int &m) {
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  h = t.tm_hour;
  m = t.tm_min;
}
