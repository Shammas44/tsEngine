#ifndef Db_h
#define Db_h
#include <sqlite3.h>
#include <time.h>
#include <sfix/sfix.h>

#define T Db

typedef struct T T;

struct T {
  sqlite3 *__db;
  char *__name;
  void (*destructor)(T*self);
  void (*close)(T *self);
  int (*open)(T *self);
  int (*add_equity)(T *self, double equity, time_t timestamp );
  int (*add_order)(T *self,SFIX_Order *order );
  int (*clear)(T *self);
};

T* db_constructor(char* name);

#undef T
#endif
