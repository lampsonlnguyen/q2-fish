/* Local date for daily challenges.
 *
 * The Q2's RTC holds UTC and the player keeps its time zone only as an index
 * (TIMEZONE= in /mnt/data/config.ini, the order of TIMEZONES in Q2 Pod's
 * tools/build.py). Card apps get no TZ they could resolve without libc, so the
 * index is mapped here to a standard offset plus one of a few daylight-saving
 * rules. Pure arithmetic, no platform calls, so it runs in the host tests. */
#include "clock.h"

enum { DST_NONE, DST_US, DST_EU, DST_AU, DST_NZ, DST_LHI };
static const struct { short std_min; unsigned char rule; } zones[TZ_COUNT] = {
    { -720, DST_NONE }, { -660, DST_NONE }, { -600, DST_NONE }, { -540, DST_US },   /*  0 Baker, Midway, Honolulu, Anchorage */
    { -480, DST_US },   { -420, DST_US },   { -360, DST_NONE }, { -300, DST_US },   /*  4 Los Angeles, Denver, Mexico City, New York */
    { -240, DST_US },   { -210, DST_US },   { -180, DST_NONE }, {  -60, DST_EU },   /*  8 Halifax, St. John's, Buenos Aires, Azores */
    {    0, DST_EU },   {   60, DST_EU },   {  120, DST_EU },   {  180, DST_NONE }, /* 12 London, Amsterdam, Bucharest, Kuwait */
    {  210, DST_NONE }, {  240, DST_NONE }, {  270, DST_NONE }, {  300, DST_NONE }, /* 16 Tehran, Muscat, Kabul, Karachi */
    {  360, DST_NONE }, {  420, DST_NONE }, {  480, DST_NONE }, {  540, DST_NONE }, /* 20 Dhaka, Bangkok, Shanghai, Tokyo */
    {  570, DST_AU },   {  600, DST_AU },   {  720, DST_NONE }, { -570, DST_NONE }, /* 24 Adelaide, Sydney, Fiji, Marquesas */
    { -120, DST_NONE }, {  330, DST_NONE }, {  345, DST_NONE }, {  390, DST_NONE }, /* 28 S. Georgia, Colombo, Kathmandu, Yangon */
    {  525, DST_NONE }, {  630, DST_LHI },  {  660, DST_NONE }, {  765, DST_NZ },   /* 32 Eucla, Lord Howe, Noumea, Chatham */
    {  780, DST_NONE }, {  840, DST_NONE }, { -360, DST_US },   { -420, DST_NONE }, /* 36 Tongatapu, Kiritimati, Chicago, Phoenix */
    {  330, DST_NONE }, {  600, DST_NONE }, {  720, DST_NZ },                       /* 40 Kolkata, Brisbane, Auckland */
};

/* Buenos Aires, Adelaide, Sydney, Fiji, Marquesas, S. Georgia, Eucla, Lord
 * Howe, Noumea, Chatham, Tongatapu, Brisbane, Auckland (32-bit masks: no
 * libgcc for 64-bit shifts on the MIPS build) */
int clock_southern(int tz) {
    static const unsigned lo = 1u << 10 | 1u << 24 | 1u << 25 | 1u << 26 | 1u << 27 | 1u << 28;
    static const unsigned hi = 1u << 0 | 1u << 1 | 1u << 2 | 1u << 3 | 1u << 4 | 1u << 9 | 1u << 10;   /* 32.. */
    if (tz < 0 || tz >= TZ_COUNT) return 0;
    return (int)((tz < 32 ? lo >> tz : hi >> (tz - 32)) & 1u);
}

/* days since 1970-01-01 for a civil date (Howard Hinnant's algorithm) */
/* All divisions here are 32-bit: the freestanding MIPS build has no libgcc
 * for 64-bit ones. Days fit an int and the clock a u32 until 2106. */
long long clock_days_from_civil(int y, int m, int d) {
    y -= m <= 2;
    int era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (unsigned)((153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1);
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return (long long)era * 146097 + (long long)doe - 719468;
}

void clock_civil_from_days(long long days, int *y, int *m, int *d) {
    int z = (int)days + 719468;
    int era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = (unsigned)(z - era * 146097);
    unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    unsigned mp = (5 * doy + 2) / 153;
    *d = (int)(doy - (153 * mp + 2) / 5 + 1);
    *m = (int)(mp < 10 ? mp + 3 : mp - 9);
    *y = (int)(yoe + era * 400) + (*m <= 2);
}

static int weekday(long long days) { int w = ((int)days + 4) % 7; return w < 0 ? w + 7 : w; }  /* 0 Sunday */

/* the n-th Sunday (n >= 1) of a month, or the last one for n == 0, as days since the epoch */
static long long sunday(int y, int m, int n) {
    if (n > 0) {
        long long first = clock_days_from_civil(y, m, 1);
        return first + (7 - weekday(first)) % 7 + 7 * (n - 1);
    }
    long long last = clock_days_from_civil(m == 12 ? y + 1 : y, m == 12 ? 1 : m + 1, 1) - 1;
    return last - weekday(last);
}

static int dst_on(int rule, int std_min, long long utc) {
    int y, m, d;
    long long local = utc + std_min * 60LL;
    clock_civil_from_days(local >= 0 ? (long long)((unsigned)local / 86400u) : 0, &y, &m, &d);
    long long s = std_min * 60LL, start, end;
    switch (rule) {
    case DST_US:   /* second Sunday of March 02:00 to first Sunday of November 02:00, local */
        start = sunday(y, 3, 2) * 86400 + 7200 - s;
        end = sunday(y, 11, 1) * 86400 + 7200 - (s + 3600);
        return utc >= start && utc < end;
    case DST_EU:   /* last Sunday of March to last Sunday of October, 01:00 UTC */
        start = sunday(y, 3, 0) * 86400 + 3600;
        end = sunday(y, 10, 0) * 86400 + 3600;
        return utc >= start && utc < end;
    case DST_AU: case DST_LHI:   /* southern: first Sunday of October to first Sunday of April */
        start = sunday(y, 10, 1) * 86400 + 7200 - s;
        end = sunday(y, 4, 1) * 86400 + (rule == DST_AU ? 10800 : 7200) - (s + (rule == DST_AU ? 3600 : 1800));
        return utc >= start || utc < end;
    case DST_NZ:   /* last Sunday of September to first Sunday of April */
        start = sunday(y, 9, 0) * 86400 + 7200 - s;
        end = sunday(y, 4, 1) * 86400 + 10800 - (s + 3600);
        return utc >= start || utc < end;
    default: return 0;
    }
}

int clock_offset_min(int tz, long long utc) {
    if (tz < 0 || tz >= TZ_COUNT) tz = TZ_DEFAULT;
    int std_min = zones[tz].std_min;
    if (!dst_on(zones[tz].rule, std_min, utc)) return std_min;
    return std_min + (zones[tz].rule == DST_LHI ? 30 : 60);
}

void clock_local_day(int tz, long long utc, int *day, int *sec) {
    long long local = utc + clock_offset_min(tz, utc) * 60LL;
    if (local < 0 || local > 0xffffffffLL) { *day = 0; *sec = 0; return; }
    unsigned u = (unsigned)local;
    *day = (int)(u / 86400u);
    *sec = (int)(u % 86400u);
}

int clock_parse_timezone(const char *ini, int len) {
    static const char key[] = "TIMEZONE=";
    for (int i = 0; i + 9 <= len; i++) {
        if (i && ini[i - 1] != '\n') continue;
        int k = 0;
        while (k < 9 && ini[i + k] == key[k]) k++;
        if (k < 9) continue;
        int n = 0, digits = 0;
        for (int j = i + 9; j < len && ini[j] >= '0' && ini[j] <= '9' && digits < 4; j++, digits++) n = n * 10 + (ini[j] - '0');
        return digits && n < TZ_COUNT ? n : TZ_DEFAULT;
    }
    return TZ_DEFAULT;
}
