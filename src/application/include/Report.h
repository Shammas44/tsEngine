#ifndef REPORT_H
#define REPORT_H
#define T Report

typedef struct T T;

typedef struct Report_entry Report_entry;

struct T {
  char *name;
  void (*add_entry)(T self, Report_entry entry);
  void (*erase)(T self);
  void (*add_header)(T self);
};

#undef T
#endif
