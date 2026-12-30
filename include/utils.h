#ifndef UTILS_H
#define UTILS_H

static inline bool ch_and(int* r, int a, int b){
  bool res = a == b;
  *r = a & b;
  return res;
}
static inline bool ch_set_and(int* r, int a){ return ch_and(r, *r, a); }

static inline bool ch_or(int* r, int a, int b){
  bool res = a == b;
  *r = a | b;
  return res;
}
static inline bool ch_set_or(int* r, int a){ return ch_and(r, *r, a); }

static inline bool ch_xor(int* r, int a, int b){
  int res = a ^ b;
  *r = res;
  return !res;
}
static inline bool ch_set_xor(int* r, int a){ return ch_and(r, *r, a); }

#endif
