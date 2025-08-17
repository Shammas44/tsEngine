#include "Uuid.h"
#include <stdbool.h>
#include <string.h>
#include <uuid/uuid.h>
#define T Uuid

static bool __compare(T self, T b);
static char *__toString(uuid_t *value);

T uuid_constructor(void) {
  /* #region*/
  T self = {};
  uuid_t id;
  uuid_generate(id);
  char *stringId = __toString(&id);
  self.value = stringId;
  self.compare = __compare;
  return self;
  /* #endregion*/
}

T uuid_by_string_constructor(char* id) {
  /* #region*/
  T self = {};
  self.value = id;
  self.compare = __compare;
  return self;
  /* #endregion*/
}

T uuid_by_value_constructor(uuid_t id) {
  /* #region*/
  T self = {};
  char *strId = __toString((uuid_t *)&id);
  self.value = strId;
  self.compare = __compare;
  return self;
  /* #endregion*/
}

static bool __compare(T self, T b) {
  /* #region*/
  return strcmp(self.value, b.value) == 0;
  /* #endregion*/
}

static char *__toString(uuid_t *value) {
  /* #region*/
  uuid_string_t out;
  uuid_unparse(*value, out);
  return strdup(out);
  /* #endregion*/
}
