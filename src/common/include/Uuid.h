#ifndef UUID_H
#define UUID_H
#include <stdbool.h>
#include <uuid/uuid.h>

#define T Uuid

typedef struct T T;

struct T {
  const char *value;
  bool (*compare)(T self, T new);
};

T uuid_constructor(void);
T uuid_by_value_constructor(uuid_t id);
T uuid_by_string_constructor(char* id);

#undef T
#endif
