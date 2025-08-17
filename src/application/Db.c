#include "Db.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#define T Db

typedef int (*Callback)(void *data, int argc, char **argv, char **azColName);

static int __open(T *self);
static void __close(T *self);
static void __destructor(T *self);
static int __clear(T *self);
static int __add_equity(T *self, double equity, time_t timestamp);
static int __add_order(T *self, SFIX_Order *order);
static int _$exec_query(T *self, const char *query, Callback callback);
static int _$create_tables(T *self);
// static int _$callback(void *data, int argc, char **argv, char **azColName);

T *db_constructor(char *name) {
  /*#region*/
  T *self = malloc(sizeof(T));
  self->__name = name;
  self->__db = NULL;
  self->open = __open;
  self->close = __close;
  self->add_equity = __add_equity;
  self->add_order = __add_order;
  self->destructor = __destructor;
  self->clear = __clear;
  return self;
  /*#endregion*/
}

static int __open(T *self) {
  /*#region*/
  int rc;
  // Open database
  rc = sqlite3_open(self->__name, &(self->__db));
  if (rc) {
    fprintf(stderr, "Can't open database: %s\n", sqlite3_errmsg(self->__db));
    return (0);
  } else {
    rc = _$create_tables(self);
  }
  return rc;
  /*#endregion*/
}

static void __close(T *self) {
  /*#region*/
  if (self->__db) {
    sqlite3_close(self->__db);
    self->__db = NULL;
  }
  /*#endregion*/
}

static void __destructor(T *self) {
  /*#region*/
  free(self);
  /*#endregion*/
}

static int __add_equity(T *self, double equity, time_t timestamp) {
  /*#region*/
  char entry[100];
  const char *sql = "INSERT INTO EQUITY (VALUE,TIMESTAMP) "
                    "VALUES (%f, '%ld');";
  sprintf(entry, sql, equity, timestamp);
  return _$exec_query(self, entry, NULL);
  /*#endregion*/
}

static int __add_order(T *self, SFIX_Order *order) {
  /*#region*/
  sqlite3 *db = self->__db;
  const char *sql = "INSERT INTO EVENT "
                    "(TIMESTAMP, ID, TYPE, STATUS, SIDE, PRICE, CURRENCY) "
                    "VALUES (?, ?, ?, ?, ?, ?, ?);";

  sqlite3_stmt *stmt;
  int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
  if (rc != SQLITE_OK) {
    fprintf(stderr, "Cannot prepare statement: %s\n", sqlite3_errmsg(db));
    return rc;
  }

  char id[SFIX_UUID_LENGTH]= {0};
  order->id.get(order->id,id);
  sqlite3_bind_int64(stmt, 1, order->timestamp);
  sqlite3_bind_text(stmt, 2, id, -1, SQLITE_STATIC);
  sqlite3_bind_int(stmt, 3, order->type);
  sqlite3_bind_int(stmt, 4, order->status);
  sqlite3_bind_int(stmt, 5, order->side);
  sqlite3_bind_double(stmt, 6, order->size);
  sqlite3_bind_double(stmt, 7, order->price);
  sqlite3_bind_text(stmt, 8, order->symbol, -1, SQLITE_STATIC);

  rc = sqlite3_step(stmt);
  if (rc != SQLITE_DONE) {
    fprintf(stderr, "Execution failed: %s\n", sqlite3_errmsg(db));
  }

  sqlite3_finalize(stmt);
  return rc;
  /*#endregion*/
}

static int __clear(T *self) {
  /*#region*/
  const char *sql1 = "DELETE FROM EQUITY;";
  const char *sql2 = "DELETE FROM EVENT;";

  const char **sql[] = {&sql1, &sql2};
  for (unsigned long i = 0; i < sizeof(sql) / sizeof(sql[0]); i++) {
    int err = _$exec_query(self, *sql[i], NULL);
    if (err) {
      return err;
    }
  }
  return 0;
  /*#endregion*/
}

static int _$exec_query(T *self, const char *query, Callback callback) {
  /*#region*/
  int rc;
  sqlite3 *db = self->__db;
  char *errMsg = 0;
  rc = sqlite3_exec(db, query, callback, 0, &errMsg);
  if (rc != SQLITE_OK) {
    fprintf(stderr, "SQL error: %s\n", errMsg);
    sqlite3_free(errMsg);
  }
  return rc;
  /*#endregion*/
}

static int _$create_tables(T *self) {
  /*#region*/
  const char *table1 = "CREATE TABLE IF NOT EXISTS EQUITY("
                       "ID INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL,"
                       "TIMESTAMP TEXT NOT NULL,"
                       "VALUE REAL NOT NULL);";

  const char *table2 = "CREATE TABLE IF NOT EXISTS EVENT("
                       "TIMESTAMP INTEGER NOT NULL,"
                       "ID TEXT NOT NULL,"
                       "TYPE INTEGER NOT NULL,"
                       "STATUS INTEGER NOT NULL,"
                       "SIDE INTEGER NOT NULL,"
                       "PRICE REAL NOT NULL,"
                       "CURRENCY  CHAR(4) NOT NULL)";

  const char **tables[] = {&table1, &table2};
  for (unsigned long i = 0; i < sizeof(tables) / sizeof(tables[0]); i++) {
    int err = _$exec_query(self, *tables[i], NULL);
    if (err) {
      return err;
    }
  }
  return 0;
  /*#endregion*/
}

// static int _$callback(void *data, int argc, char **argv, char **azColName) {
//   /*#region*/
//   int i;
//   fprintf(stderr, "%s: \n", (const char *)data);
//   for (i = 0; i < argc; i++) {
//     printf("%s = %s\n", azColName[i], argv[i] ? argv[i] : "NULL");
//   }
//   printf("\n");
//   return 0;
//   /*#endregion*/
// }
