// common_types.h
#ifndef COMMON_TYPES_H
#define COMMON_TYPES_H

enum ReportPeriod {
    LastWeek,
    LastMonth,
    LastYear
};

struct SizeUsage {
    int small = 0;
    int medium = 0;
    int big = 0;
    int huge = 0;
};

struct SizeRevenue {
    double small = 0.0;
    double medium = 0.0;
    double big = 0.0;
    double huge = 0.0;
};

#endif // COMMON_TYPES_H
