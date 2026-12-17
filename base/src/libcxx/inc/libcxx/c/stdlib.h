#pragma once

#ifdef __cplusplus
#  define XOS_C_INLINE inline
extern "C"
{
#else
#  define XOS_C_INLINE static inline
#endif

  typedef struct
  {
    int quot, rem;
  } div_t;

  typedef struct
  {
    long quot, rem;
  } ldiv_t;

  typedef struct
  {
    long long quot, rem;
  } lldiv_t;

  XOS_C_INLINE div_t div(int x, int y)
  {
    div_t r = {x / y, x % y};
    return r;
  }

  XOS_C_INLINE ldiv_t ldiv(long x, long y)
  {
    ldiv_t r = {x / y, x % y};
    return r;
  }

  XOS_C_INLINE lldiv_t lldiv(long long x, long long y)
  {
    lldiv_t r = {x / y, x % y};
    return r;
  }

#ifdef __cplusplus
}
#endif
#undef XOS_C_INLINE
