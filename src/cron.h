#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

// Cron de 5 campos: minuto, hora, dia, mes, dia de semana (0 y 7 = domingo). Acepta * , - y /.
class Cron {
 public:
  bool parse(const char *text) {
    uint64_t fields[5];
    static constexpr int FROM[] = {0, 0, 1, 1, 0}, TO[] = {59, 23, 31, 12, 7};
    for (int i = 0; i < 5; i++) {
      while (*text == ' ') text++;
      if (i == 2) anyDay = *text == '*';
      if (i == 4) anyWeekday = *text == '*';
      if (!parseField(text, FROM[i], TO[i], fields[i])) return false;
    }
    while (*text == ' ') text++;
    if (*text) return false;
    minutes = fields[0], hours = fields[1], days = fields[2], months = fields[3];
    weekdays = fields[4] | (fields[4] >> 7 & 1);
    return next(0) != 0;  // algo como "31 de febrero" no llega nunca
  }

  // Primer momento posterior a `now` que cumple, los dos en hora local. 0 si no hay ninguno.
  time_t next(time_t now) const {
    const time_t start = (now / 60 + 1) * 60;
    int minute = start % 86400 / 60;
    for (time_t day = start / 86400, last = day + 366 * 8; day < last; day++, minute = 0) {
      if (!matchesDay(day * 86400)) continue;
      for (; minute < 1440; minute++) {
        if (hours >> minute / 60 & 1 && minutes >> minute % 60 & 1) return day * 86400 + minute * 60;
      }
    }
    return 0;
  }

 private:
  uint64_t minutes = 0, hours = 0, days = 0, months = 0, weekdays = 0;
  bool anyDay = true, anyWeekday = true;

  static bool number(const char *&p, int &value) {
    if (*p < '0' || *p > '9') return false;
    for (value = 0; *p >= '0' && *p <= '9'; p++) {
      if ((value = value * 10 + *p - '0') > 99) return false;
    }
    return true;
  }

  static bool parseField(const char *&p, int low, int high, uint64_t &mask) {
    mask = 0;
    while (true) {
      int from = low, to = high, step = 1;
      if (*p == '*') {
        p++;
      } else {
        if (!number(p, from)) return false;
        to = from;
        if (*p == '-' && !number(++p, to)) return false;
        else if (*p == '/') to = high;
      }
      if (*p == '/' && (!number(++p, step) || !step)) return false;
      if (from < low || to > high || from > to) return false;
      for (int i = from; i <= to; i += step) mask |= 1ULL << i;
      if (*p != ',') break;
      p++;
    }
    return *p == ' ' || !*p;
  }

  bool matchesDay(time_t t) const {
    const tm date = *gmtime(&t);
    if (!(months >> (date.tm_mon + 1) & 1)) return false;
    const bool day = days >> date.tm_mday & 1, weekday = weekdays >> date.tm_wday & 1;
    // Como en cron: si se piden dia y dia de semana, alcanza con uno.
    return anyDay || anyWeekday ? day && weekday : day || weekday;
  }
};
