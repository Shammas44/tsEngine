#include "Db.h"
#include <logger/logger.h>
#include <memd/memd.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <strat/strat.h>
#include <string.h>
#define T STRAT_Metadata
#define PROPERTY_LEN 8

typedef struct {
  pthread_mutex_t mutex;
  double capital;
  double initial_capital;
  double market_position;
  double equity;
  double last_price;
  char strategy[64];
  double spread;
  int number_of_trades;
  double broker_commision_dpm;
  Db *db;
} Private;

static void __destructor(T *self);
static void __update_equity(T *self, SFIX_Candle *candle);
static double __get_equity(T *self);
static double __get_available_funds(T *self);
static double __get_capital(T *self);
static double __get_market_position(T *self);
static void __update_market_position(T *self, SFIX_Order *order);
static double __get_number_of_trades(T *self);
static double __get_last_price(T *self);
static double __get_spread(T *self);
static double __get_broker_commision_dpm(T *self);
static const char *__get_strategy(T *self);
static void __set_strategy(T *self, char name[64]);
static void __print(T *self);
static void __reset(T *self);
static int __to_fix(T *self, char out[SFIX_MSG_SIZE(8)]);

T *metadata_constructor(STRAT_State state) {
  /*#region*/
  T *self = malloc(sizeof(T));
  self->destructor = __destructor;
  self->update_equity = __update_equity;
  self->get_equity = __get_equity;
  self->get_available_funds = __get_available_funds;
  self->get_capital = __get_capital;
  self->get_market_position = __get_market_position;
  self->update_market_position = __update_market_position;
  self->get_number_of_trades = __get_number_of_trades;
  self->get_last_price = __get_last_price;
  self->get_spread = __get_spread;
  self->get_broker_commision_dpm = __get_broker_commision_dpm;
  self->get_strategy = __get_strategy;
  self->set_strategy = __set_strategy;
  self->print = __print;
  self->reset = __reset;
  self->to_fix = __to_fix;
  Private *private = malloc(sizeof(Private));
  memset(private, 0, sizeof(Private));
  private->db = db_constructor("db.sqlite");
  int err = private->db->open(private->db);
  if (err) {
    fprintf(stderr, "Unable to connect to db");
    return NULL;
  }
  private->capital = state.capital;
  private->initial_capital = state.capital;
  private->spread = state.spread;
  private->broker_commision_dpm = state.broker_commision_dpm;
  strncpy(private->strategy, state.strategy, sizeof(state.strategy) - 1);
  private->strategy[sizeof(private->strategy) - 1] = '\0';
  pthread_mutex_init(&private->mutex, NULL);
  self->__private = private;
  return self;
  /*#endregion*/
}

void __destructor(T *self) {
  /*#region*/
  Private *private = self->__private;
  Db *db = private->db;
  db->destructor(db);
  free(private);
  free(self);
  /*#endregion*/
}

static void __update_equity(T *self, SFIX_Candle *candle) {
  /*#region*/
  Private *private = self->__private;
  pthread_mutex_lock(&private->mutex);
  Db *db = private->db;
  private->equity +=
      (candle->close - private->last_price) * private->market_position;
  db->add_equity(db, private->equity, candle->timestamp);
  private->last_price = candle->close;
  pthread_mutex_unlock(&private->mutex);
  /*#endregion*/
}

static double __get_equity(T *self) {
  /*#region*/
  Private *private = self->__private;
  pthread_mutex_lock(&private->mutex);
  double value = private->equity;
  pthread_mutex_unlock(&private->mutex);
  return value;
  /*#endregion*/
}

static double __get_available_funds(T *self) {
  /*#region*/
  Private *private = self->__private;
  pthread_mutex_lock(&private->mutex);
  double value =
      (private->capital + private->equity) * 1 - private->market_position;
  pthread_mutex_unlock(&private->mutex);
  return value;
  /*#endregion*/
}

static double __get_capital(T *self) {
  /*#region*/
  Private *private = self->__private;
  pthread_mutex_lock(&private->mutex);
  double value = private->capital;
  pthread_mutex_unlock(&private->mutex);
  return value;
  /*#endregion*/
}

static double __get_market_position(T *self) {
  /*#region*/
  Private *private = self->__private;
  pthread_mutex_lock(&private->mutex);
  double value = private->market_position;
  pthread_mutex_unlock(&private->mutex);
  return value;
  /*#endregion*/
}

static void __update_market_position(T *self, SFIX_Order *order) {
  /*#region*/
  Private *private = self->__private;
  pthread_mutex_lock(&private->mutex);
  double price = order->size * order->price;
  if (order->side == SFIX_ORDER_SIDE_BUY) {
    private->market_position += order->size;
    private->capital -= price;
  }
  if (order->side == SFIX_ORDER_SIDE_SELL) {
    private->market_position -= order->size;
    private->capital += price;
  }
  Db *db = private->db;
  private->number_of_trades += 1;
  db->add_order(db, order);
  pthread_mutex_unlock(&private->mutex);
  /*#endregion*/
}

static double __get_last_price(T *self) {
  /*#region*/
  Private *private = self->__private;
  pthread_mutex_lock(&private->mutex);
  double value = private->last_price;
  pthread_mutex_unlock(&private->mutex);
  return value;
  /*#endregion*/
}

static void __print(T *self) {
  /*#region*/
  Private *private = self->__private;
  printf("capital: %.10f\n", private->capital);
  printf("market_position: %.10f\n", private->market_position);
  printf("equity: %.10f\n", private->equity);
  printf("last_price: %.10f\n", private->last_price);
  printf("strategy: %s\n", private->strategy);
  printf("spread: %.10f\n", private->spread);
  printf("broker_commision_dpm: %.10f\n", private->broker_commision_dpm);
  printf("number_of_trades: %d\n\n", private->number_of_trades);
  /*#endregion*/
}

static double __get_number_of_trades(T *self) {
  /*#region*/
  Private *private = self->__private;
  pthread_mutex_lock(&private->mutex);
  double value = private->number_of_trades;
  pthread_mutex_unlock(&private->mutex);
  return value;
  /*#endregion*/
}

static double __get_spread(T *self) {
  /*#region*/
  Private *private = self->__private;
  pthread_mutex_lock(&private->mutex);
  double value = private->spread;
  pthread_mutex_unlock(&private->mutex);
  return value;
  /*#endregion*/
}

static double __get_broker_commision_dpm(T *self) {
  /*#region*/
  Private *private = self->__private;
  pthread_mutex_lock(&private->mutex);
  double value = private->broker_commision_dpm;
  pthread_mutex_unlock(&private->mutex);
  return value;
  /*#endregion*/
}

static const char *__get_strategy(T *self) {
  /*#region*/
  Private *private = self->__private;
  pthread_mutex_lock(&private->mutex);
  char *value = private->strategy;
  pthread_mutex_unlock(&private->mutex);
  return value;
  /*#endregion*/
}

static void __set_strategy(T *self, char name[64]) {
  Private *private = self->__private;
  pthread_mutex_lock(&private->mutex);
  strncpy(private->strategy, name, 64);
  private->strategy[sizeof(private->strategy) - 1] = '\0';
  pthread_mutex_unlock(&private->mutex);
  return;
  /*#endregion*/
}

static void __reset(T *self) {
  /*#region*/
  Private *private = self->__private;
  pthread_mutex_lock(&private->mutex);
  private->capital = private->initial_capital;
  private->market_position = 0;
  private->equity = 0;
  private->last_price = 0;
  private->number_of_trades = 0;
  Db *db = private->db;
  db->clear(db);
  pthread_mutex_unlock(&private->mutex);
  /*#endregion*/
}

static int __to_fix(T *self, char out[SFIX_MSG_SIZE(8)]) {
  /*#region*/
  Private *private = self->__private;
  SFIX_Pair pairs[PROPERTY_LEN] = {0};
  int i = 0;
  SFIX_double_to_string(private->capital, SFIX_Tag_Capital, &pairs[i++]);
  SFIX_double_to_string(private->market_position, SFIX_Tag_Market_position,
                        &pairs[i++]);
  SFIX_double_to_string(private->equity, SFIX_Tag_Equity, &pairs[i++]);
  SFIX_double_to_string(private->last_price, SFIX_Tag_Last_price, &pairs[i++]);
  SFIX_string_to_string(private->strategy, SFIX_Tag_Strategy, &pairs[i++]);
  SFIX_double_to_string(private->spread, SFIX_Tag_Spread, &pairs[i++]);
  SFIX_int_to_string(private->number_of_trades, SFIX_Tag_Number_of_trades,
                     &pairs[i++]);
  SFIX_double_to_string(private->broker_commision_dpm,
                        SFIX_Tag_Broker_commision_dpm, &pairs[i++]);

  int length = sizeof(pairs) / sizeof(pairs[0]);

  int msgLength = SFIX_compose(out, 'S', pairs, length);
  if (msgLength <= 0) {
    LOG_ERROR("Unable to compose state message");
  }
  return 0;
  /*#endregion*/
}

#undef T
