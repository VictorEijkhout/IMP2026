// Unit tests for shift / multiple / divide on coordinate<d> and domain<d>.
#include <map>
#include <stdexcept>
#include "domain.hpp"
#include "test_common.hpp"

namespace {
// Coordinate whose i-th component is base + i*step: distinct values per dimension.
template <std::size_t d>
coordinate<d> ramp(long long base, long long step) {
  coordinate<d> c;
  for (std::size_t i = 0; i < d; ++i) c[i] = base + static_cast<long long>(i) * step;
  return c;
}
}  // namespace

TEST_CASE("2D examples from the specification", "[operation]") {
  coordinate<2> p{6, 9};
  CHECK(p.shift({1, 0}) == coordinate<2>{7, 9});
  CHECK(p.divide({2, 1}) == coordinate<2>{3, 9});
  CHECK(p.multiple({1, 3}) == coordinate<2>{6, 27});
  CHECK(p == coordinate<2>{6, 9});  // original unchanged
}

TEMPLATE_TEST_CASE("coordinate shift", "[operation][coordinate]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  C p = ramp<d>(10, 1);  // (10,11,12)

  CHECK(p.shift(C(0)) == p);
  CHECK(p.shift(C(5)) == ramp<d>(15, 1));
  CHECK(p.shift(C(-10)) == ramp<d>(0, 1));
  CHECK(p.shift(ramp<d>(1, 2)).shift(ramp<d>(-1, -2)) == p);  // inverse
  CHECK(p.shift(ramp<d>(1, 2)) == p.shift(ramp<d>(1, 2)));    // deterministic

  C only_first(0);  // shift in one dimension only
  only_first[0] = 3;
  C expect = p;
  expect[0] += 3;
  CHECK(p.shift(only_first) == expect);
}

TEMPLATE_TEST_CASE("coordinate multiple", "[operation][coordinate]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  C p = ramp<d>(2, 1);  // (2,3,4)

  CHECK(p.multiple(C(1)) == p);
  CHECK(p.multiple(C(0)) == C(0));
  CHECK(p.multiple(C(3)) == ramp<d>(6, 3));
  CHECK(p.multiple(C(-1)) == ramp<d>(-2, -1));
  CHECK(p.multiple(ramp<d>(1, 2)).product() == p.product() * ramp<d>(1, 2).product());
}

TEMPLATE_TEST_CASE("coordinate divide", "[operation][coordinate]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  C p = ramp<d>(12, 6);  // (12,18,24)

  CHECK(p.divide(C(1)) == p);
  CHECK(p.divide(C(6)) == ramp<d>(2, 1));
  CHECK(C(7).divide(C(2)) == C(3));     // integer division truncates
  CHECK(C(-7).divide(C(2)) == C(-3));   // ... toward zero
  CHECK(p.multiple(C(4)).divide(C(4)) == p);  // multiple then divide round-trips

  C q(1);
  q[0] = 5;  // divide only the first component
  C expect = p;
  expect[0] = 12 / 5;
  CHECK(p.divide(q) == expect);

  CHECK_THROWS_AS(p.divide(C(0)), std::invalid_argument);
  if constexpr (d > 1) {
    C z(2);
    z[d - 1] = 0;  // zero in a single component is enough
    CHECK_THROWS_AS(p.divide(z), std::invalid_argument);
  }
}

TEMPLATE_TEST_CASE("domain operations act on both corners", "[operation][domain]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  C P = ramp<d>(4, 2), Q = ramp<d>(10, 4);
  domain<d> D(P, Q);
  C s = ramp<d>(1, 1);

  SECTION("shift") {
    domain<d> R = D.shift(s);
    CHECK(R.first() == P.shift(s));
    CHECK(R.last() == Q.shift(s));
    CHECK(R.extent() == D.extent());  // translation preserves shape
    CHECK(R.size() == D.size());
  }
  SECTION("multiple") {
    C m = ramp<d>(2, 1);
    domain<d> R = D.multiple(m);
    CHECK(R.first() == P.multiple(m));
    CHECK(R.last() == Q.multiple(m));
    CHECK(R.extent() == D.extent().multiple(m));
  }
  SECTION("divide") {
    C q(2);
    domain<d> R = D.divide(q);
    CHECK(R.first() == P.divide(q));
    CHECK(R.last() == Q.divide(q));
    CHECK(R.first() == ramp<d>(2, 1));
  }
  SECTION("original is unchanged") {
    D.shift(s);
    D.multiple(s);
    D.divide(C(2));
    CHECK(D.first() == P);
    CHECK(D.last() == Q);
  }
}

TEMPLATE_TEST_CASE("shifting a domain shifts its points", "[operation][domain]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> D(C(0), C(3));
  C s = ramp<d>(2, 5);
  domain<d> R = D.shift(s);

  // n is in D exactly when n+s is in the shifted domain, and the point sets correspond
  std::map<point_key<d>, int> shifted_points;
  D.for_each([&](const C& n) {
    CHECK(R.contains(n.shift(s)));
    ++shifted_points[key(n.shift(s))];
  });
  R.for_each([&](const C& n) { CHECK(shifted_points.count(key(n)) == 1); });
  CHECK(static_cast<long long>(shifted_points.size()) == R.size());
}

TEMPLATE_TEST_CASE("scaling a domain from the origin by k gives k^d times the points",
                   "[operation][domain]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> D(C(0), C(3));  // 3^d points
  CHECK(D.size() == ipow(3, d));
  CHECK(D.multiple(C(2)).size() == ipow(2, d) * ipow(3, d));
  CHECK(D.multiple(C(2)).divide(C(2)) == D);  // round trip
}
