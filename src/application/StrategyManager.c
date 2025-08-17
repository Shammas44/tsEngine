#include "StrategyManager.h"
#include <dlfcn.h> // For dynamic linking functions (dlopen, dlsym, dlclose)
#include <logger/logger.h>
#include <stdio.h>
#include <stdlib.h> // For exit()

#define T StrategyManager

typedef struct {
  STRAT_Metadata *metadata;
  STRAT_Strategy *strategy;
  void *handle;
  char *lib_path;
} Private;

static int __set_strategy(T *self, char name[64]);
static void __destructor(T *self);
static void __reset(T *self);
static void __run(T *self, SFIX_Candle *candle, STRAT_Signal *out,
                  int *out_count);

T *strategyManager_constructor(STRAT_Metadata *metadata) {
  /*#region*/
  if (metadata == NULL)
    return NULL;
  T *self = malloc(sizeof(T));
  self->run = __run;
  self->destructor = __destructor;
  self->reset = __reset;
  self->set_strategy = __set_strategy;
  Private *private = malloc(sizeof(Private));
  private->strategy = NULL;
  private->metadata = metadata;
  self->__private = private;
  return self;
  /*#endregion*/
}

static void __reset(T *self) {
  /*#region*/
  Private *private = self->__private;
  STRAT_Strategy *strategy = private->strategy;
  strategy->reset(strategy);
  /*#endregion*/
}

static void __destructor(T *self) {
  /*#region*/
  free(self->__private);
  free(self);
  Private *private = self->__private;
  dlclose(private->handle);
  /*#endregion*/
}

static void __run(T *self, SFIX_Candle *candle, STRAT_Signal *out,
                  int *out_count) {
  /*#region*/
  Private *private = self->__private;
  STRAT_Metadata *metadata = private->metadata;
  STRAT_Strategy *strategy = private->strategy;
  (void)(self);
  (void)(candle);
  (void)(out);
  (void)(out_count);

  if (strategy == NULL) {
    LOG_ERROR("Strategy not found");
    return;
  }

  metadata->update_equity(metadata, candle);
  int error = strategy->execute(strategy, candle, out, out_count);

  if (error) {
    printf("Dynamic call failed.\n");
  }
  /*#endregion*/
}

static int __set_strategy(T *self, char strategy_name[64]) {
  /*#region*/
  Private *private = self->__private;
  STRAT_Metadata *metadata = private->metadata;
  // Path to the external library (adjust as needed for your system)
  // On Linux/macOS, shared libraries usually start with 'lib' and end with
  // '.so' or '.dylib' We'll compile external_library.c into libexternal.so
  char name[100] = "";
  snprintf(name, 64, "/usr/local/lib/libts_%s.so", strategy_name);
  private->lib_path = name;

  void *handle;
  STRAT_Strategy_constructor strategy_constructor_func;

  // 1. Open the external library
  // RTLD_LAZY: Resolve symbols as needed
  // RTLD_NOW: Resolve all symbols immediately (can be slower but catches errors
  // earlier)
  handle = dlopen(private->lib_path, RTLD_LAZY);
  if (!handle) {
    fprintf(stderr, "Error: Could not open library %s - %s\n",
            private->lib_path, dlerror());
    return 1; // Indicate failure
  }
  private->handle = handle;

  // Clear any previous errors
  dlerror();

  // 2. Get a pointer to the 'strategy_constructor' function
  // Cast to void* first to suppress compiler warnings about incompatible
  // pointer types
  *(void **)(&strategy_constructor_func) =
      dlsym(handle, "strategy_constructor");

  // Check for errors after dlsym
  const char *dlsym_error = dlerror();
  if (dlsym_error) {
    fprintf(
        stderr,
        "Error: Could not find function 'strategy_constructor' in %s - %s\n",
        private->lib_path, dlsym_error);
    dlclose(handle); // Close the library on error
    return 1;        // Indicate failure
  }
  STRAT_Strategy *strategy = strategy_constructor_func(private->metadata);
  if (strategy == NULL) {
    LOG_ERROR("Cannot build strategy");
    return 1;
  }
  char msg[30];
  sprintf(msg, "Strategy %s set", strategy_name);
  metadata->set_strategy(metadata, strategy_name);
  LOG_INFO(msg);

  if (private->strategy != NULL) {
    STRAT_Strategy *currentStrategy = private->strategy;
    currentStrategy->destructor(currentStrategy);
  }
  private->strategy = strategy;
  return 0;
  /*#endregion*/
}
