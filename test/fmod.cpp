/* Boost test/fmod.cpp
 * test the fmod with specially crafted integer intervals
 *
 * Copyright 2002-2003 Guillaume Melquiond
 *
 * Distributed under the Boost Software License, Version 1.0.
 * (See accompanying file LICENSE_1_0.txt or
 * copy at http://www.boost.org/LICENSE_1_0.txt)
 */

#include <boost/numeric/interval/interval.hpp>
#include <boost/numeric/interval/arith.hpp>
#include <boost/numeric/interval/arith2.hpp>
#include <boost/numeric/interval/utility.hpp>
#include <boost/numeric/interval/checking.hpp>
#include <boost/numeric/interval/rounding.hpp>
#include <boost/numeric/interval/hw_rounding.hpp>
#include <boost/core/lightweight_test.hpp>
#include "bugs.hpp"
#include <cfenv>

struct my_rounded_arith {
  int sub_down(int x, int y) { return x - y; }
  int sub_up  (int x, int y) { return x - y; }
  int mul_down(int x, int y) { return x * y; }
  int mul_up  (int x, int y) { return x * y; }
  int div_down(int x, int y) {
    int q = x / y;
    return (x % y < 0) ? (q - 1) : q;
  }
  int int_down(int x) { return x; }
};

using namespace boost;
using namespace numeric;
using namespace interval_lib;

typedef change_rounding<interval<int>, save_state_nothing<my_rounded_arith> >::type I;

// to_int must round a long double with rintl: rint converts it to double
// first, and fmod(2^60 + 1, 1) then misses 0.
void test_long_double() {
  typedef interval<long double> L;
  if (std::numeric_limits<long double>::digits < 62) return;
  long double big = 1152921504606846977.0L, one = 1;  // 2^60 + 1
  BOOST_TEST(in_zero(fmod(L(big), L(one))));
}

template<class T> void test_large_quotient() {
  typedef interval<T> F;
  const int digits = std::numeric_limits<T>::digits;
  const T x = std::ldexp(T(1), digits + 1);
  const T y = T(1.5);
  const T r = ((digits + 2) % 2 == 0) ? T(0.5) : T(1);
  BOOST_TEST(equal(fmod(F(x), F(y)), F(r)));
  BOOST_TEST(equal(fmod(F(x), y), F(r)));
  BOOST_TEST(equal(fmod(x, F(y)), F(r)));
  BOOST_TEST(equal(fmod(F(-x), F(y)), F(y - r)));
  BOOST_TEST(equal(fmod(F(-x), y), F(y - r)));
  BOOST_TEST(equal(fmod(-x, F(y)), F(y - r)));
}

void test_double_quotient_boundary() {
  typedef interval<double> D;
  const double x = 18014398509481982.0, y = 1.5;
  BOOST_TEST(equal(fmod(D(x), D(y)), D(0.5)));
  BOOST_TEST(equal(fmod(D(x), y), D(0.5)));
  BOOST_TEST(equal(fmod(x, D(y)), D(0.5)));
  // The same integer must be used for every point of both intervals.
  D r = fmod(D(x, x + 2), D(y));
  BOOST_TEST(r.lower() == 0.5 && r.upper() >= 2.5);
}


void test_nonpoint_and_policies() {
  typedef interval<double> D;
  const double x = 18014398509481982.0, y = 1.5;
  const double yh = std::nextafter(y, 2.0);
  // n = 12009599006321319; x-n*yh is this exactly representable dyadic.
  const double lower = 3752999689475417.0 / 4503599627370496.0;
  D r = fmod(D(x), D(y, yh));
  BOOST_TEST(r.lower() >= 0 && r.lower() < yh);
  BOOST_TEST(r.lower() <= lower && r.upper() >= 3.5);
  r = fmod(x, D(y, yh));
  BOOST_TEST(r.lower() <= lower && r.upper() >= 3.5);

  typedef change_rounding<D, save_state<rounded_arith_std<double> > >::type P;
  BOOST_TEST(equal(fmod(P(x), P(y)), P(0.5)));
  typedef change_checking<D, checking_base<double> >::type E;
  BOOST_TEST(empty(fmod(E::empty(), E(y))));
  BOOST_TEST(empty(fmod(E(x), E::empty())));
  const int previous = std::fegetround();
  const int modes[] = { FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO };
  for (unsigned i = 0; i < sizeof(modes) / sizeof(modes[0]); ++i) {
    std::fesetround(modes[i]);
    BOOST_TEST(equal(fmod(D(x), D(y)), D(0.5)));
    BOOST_TEST(std::fegetround() == modes[i]);
  }
  std::fesetround(previous);
}

int main() {

  BOOST_TEST(equal(fmod(I(6,9), 7), I(6,9)));
  BOOST_TEST(equal(fmod(6, I(7,8)), I(6,6)));
  BOOST_TEST(equal(fmod(I(6,9), I(7,8)), I(6,9)));

  BOOST_TEST(equal(fmod(I(13,17), 7), I(6,10)));
  BOOST_TEST(equal(fmod(13, I(7,8)), I(5,6)));
  BOOST_TEST(equal(fmod(I(13,17), I(7,8)), I(5,10)));

  BOOST_TEST(equal(fmod(I(-17,-13), 7), I(4,8)));
  BOOST_TEST(equal(fmod(-17, I(7,8)), I(4,7)));
  BOOST_TEST(equal(fmod(I(-17,-13), I(7,8)), I(4,11)));

  test_long_double();
  test_large_quotient<float>();
  test_large_quotient<double>();
  test_large_quotient<long double>();
  test_double_quotient_boundary();
  test_nonpoint_and_policies();

  return boost::report_errors();
}
