#include "common.h"

// (a · b) mod m = ( a · ∑ᵢⁿ bᵢ · 2ⁱ ) mod m = ( ∑ᵢⁿ bᵢ · ((a · 2ⁱ) mod m) ) mod m

uint64_t MultModulo(uint64_t a, uint64_t b, uint64_t mod) {
  uint64_t result = 0;
  a = a % mod;
  while (b > 0) {
    if (b % 2 == 1)
      result = (result + a) % mod; // a*b = a*(1 + 2 + 4 + 8 ) = (a*1) mod + (a*2) mod + (a*4) mod .. разбиваем b 
      // 5*13, 
      // 13=8+4+1,
      // 5*13=40+20+5.

    a = (a * 2) % mod;
    b /= 2;
  }

  return result % mod;
}