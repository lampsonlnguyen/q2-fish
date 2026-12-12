#pragma once
/* Q2 Pod time zone index -> local day; see clock.c. */
enum { TZ_COUNT = 43, TZ_DEFAULT = 22 };   /* 22: Shanghai, the player's default for a missing index */

int clock_offset_min(int tz, long long utc);                  /* minutes east of UTC, DST included */
void clock_local_day(int tz, long long utc, int *day, int *sec); /* local days since 1970 and seconds into it */
int clock_parse_timezone(const char *ini, int len);           /* TIMEZONE= from config.ini, or the default */
long long clock_days_from_civil(int y, int m, int d);
void clock_civil_from_days(long long days, int *y, int *m, int *d);
int clock_southern(int tz);                                   /* zone south of the equator */
