/*
 * a day as c1x's tools say it, YYYY-MM-DD, as players read it
 */
#include <SDL2/SDL.h>
#include "days.h"
#include "tool_output.h"

static const char *const MONTHS[] = {
  "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec",
};

/* 1st, 2nd, 3rd, 21st...; 11th to 13th, like the rest, end th */
static const char *OrdinalEnding(int day_of_month) {
  if (day_of_month / 10 == 1) { return "th"; }
  switch (day_of_month % 10) {
  case 1: return "st";
  case 2: return "nd";
  case 3: return "rd";
  default: return "th";
  }
}

static int ReadDigits(const char *text, size_t count, int *number) {
  if (DigitCount(text) != count) { return 0; }
  *number = SDL_atoi(text);
  return 1;
}

static int ParseDay(const char *day, int *year, int *month, int *day_of_month) {
  if (SDL_strlen(day) != SDL_strlen("YYYY-MM-DD") || day[4] != '-' || day[7] != '-') { return 0; }
  if (!ReadDigits(day, 4, year) || !ReadDigits(day + 5, 2, month)
    || !ReadDigits(day + 8, 2, day_of_month)) { return 0; }
  return *month >= 1 && *month <= 12 && *day_of_month >= 1 && *day_of_month <= 31;
}

void ReadableDay(const char *day, char *text, size_t size) {
  int year, month, day_of_month;

  if (!ParseDay(day, &year, &month, &day_of_month)) {
    SDL_strlcpy(text, day, size);
    return;
  }
  SDL_snprintf(text, size, "%d%s %s, %d", day_of_month, OrdinalEnding(day_of_month),
    MONTHS[month - 1], year);
}
