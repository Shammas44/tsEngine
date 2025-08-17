#include "EquityReport.h"
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define T EquityReport

static void __add_entry(T self, Report_entry entry);
static void __erase(T self);
static void __add_header(T self);
static void _$add_new_line(char *filename, char *line);
static void _$erase_content(const char *filename);

T equityReport_constructor(char *report_name) {
  /*#region*/
  T self = {};
  self.name = report_name;
  self.add_entry = __add_entry;
  self.erase = __erase;
  self.add_header = __add_header;
  __erase(self);
  __add_header(self);
  return self;
  /*#endregion*/
}

static void __add_entry(T self, Report_entry entry) {
  /*#region*/
  char line[50];
  sprintf(line, "%f,%ld", entry.equity, entry.timestamp);
  _$add_new_line(self.name, line);
  /*#endregion*/
}

static void __erase(T self) {
  /*#region*/
  _$erase_content(self.name);
  /*#endregion*/
}

static void __add_header(T self) {
  /*#region*/
  char line[50];
  sprintf(line, "equity,timestamp");
  _$add_new_line(self.name, line);

} /*#endregion*/

static void _$add_new_line(char *filename, char *line) {
  /*#region*/
  FILE *file = fopen(filename, "a");
  if (file == NULL) {
    char *msg = malloc(strlen(filename) + 30);
    sprintf(msg, "Failed to open report file '%s'", filename);
    // LOG_ERROR(msg);
    free(msg);
    return;
  }
  fprintf(file, "%s\n", line);
  fclose(file);
  /*#endregion*/
}

static void _$erase_content(const char *filename) {
  /*#region*/
  FILE *file = fopen(filename, "w");
  if (file == NULL) {
    char *msg = malloc(strlen(filename) + 30);
    sprintf(msg, "Failed to open report file '%s'", filename);
    // LOG_ERROR(msg);
    free(msg);
    return;
  }
  fclose(file);
  /*#endregion*/
}

#undef T
