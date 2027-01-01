// Unit tests for the operation<d> class and coordinate::operate / domain::operate.
#include <map>
#include <stdexcept>
#include <string>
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

// ---- the operation class -------------------------------------------------------
TEMPLATE_TEST_CASE("operation stores its name and amount", "[operation]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  C a = ramp<d>(1, 1);

  for (std::string name : {"shift", "multiple", "divide"}) {
    operation<d> op(name, a);
    CHECK(op.name() == name);
    CHECK(op.amount() == a);
  }
}

TEMPLATE_TEST_CASE("operation rejects unknown names and division by zero", "[operation]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;

  CHECK_THROWS_AS(operation<d>("rotate", C(1)), std::invalid_argument);
  CHECK_THROWS_AS(operation<d>("", C(1)), std::invalid_argument);
  CHECK_THROWS_AS(operation<d>("Shift", C(1)), std::invalid_argument);  // case sensitive

  CHECK_THROWS_AS(operation<d>("divide", C(0)), std::invalid_argument);
  if constexpr (d > 1) {
    C z(2);
    z[d - 1] = 0;  // zero in a single component is enough
    CHECK_THROWS_AS(operation<d>("divide", z), std::invalid_argument);
  }
  CHECK_NOTHROW(operation<d>("shift", C(0)));     // zero is fine for shift...
  CHECK_NOTHROW(operation<d>("multiple", C(0)));  // ... and for multiple
}

TEST_CASE("operation deduces the dimension from the amount", "[operation]") {
  operation op("shift", coordinate<2>{1, 0});  // class template argument deduction
  static_assert(std::is_same_v<decltype(op), operation<2>>);
  CHECK(op.amount() == coordinate<2>{1, 0});

  operation op3(std::string("divide"), coordinate<3>{1, 2, 3});
  static_assert(std::is_same_v<decltype(op3), operation<3>>);
}

// ---- coordinate::operate -------------------------------------------------------
TEST_CASE("2D examples from the specification", "[operation]") {
  coordinate<2> p{6, 9};
  CHECK(p.operate(operation<2>("shift", {1, 0})) == coordinate<2>{7, 9});
  CHECK(p.operate(operation<2>("divide", {2, 1})) == coordinate<2>{3, 9});
  CHECK(p.operate(operation<2>("multiple", {1, 3})) == coordinate<2>{6, 27});
  CHECK(p == coordinate<2>{6, 9});  // original unchanged
}

TEMPLATE_TEST_CASE("coordinate shift", "[operation][coordinate]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  C p = ramp<d>(10, 1);  // (10,11,12)
  auto shift = [](C x, C s) { return x.operate(operation<d>("shift", s)); };

  CHECK(shift(p, C(0)) == p);
  CHECK(shift(p, C(5)) == ramp<d>(15, 1));
  CHECK(shift(p, C(-10)) == ramp<d>(0, 1));
  CHECK(shift(shift(p, ramp<d>(1, 2)), ramp<d>(-1, -2)) == p);  // inverse

  C only_first(0);  // shift in one dimension only
  only_first[0] = 3;
  C expect = p;
  expect[0] += 3;
  CHECK(shift(p, only_first) == expect);
}

TEMPLATE_TEST_CASE("coordinate multiple", "[operation][coordinate]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  C p = ramp<d>(2, 1);  // (2,3,4)
  auto multiple = [](C x, C m) { return x.operate(operation<d>("multiple", m)); };

  CHECK(multiple(p, C(1)) == p);
  CHECK(multiple(p, C(0)) == C(0));
  CHECK(multiple(p, C(3)) == ramp<d>(6, 3));
  CHECK(multiple(p, C(-1)) == ramp<d>(-2, -1));
  CHECK(multiple(p, ramp<d>(1, 2)).product() == p.product() * ramp<d>(1, 2).product());
}

TEMPLATE_TEST_CASE("coordinate divide", "[operation][coordinate]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  C p = ramp<d>(12, 6);  // (12,18,24)
  auto multiple = [](C x, C m) { return x.operate(operation<d>("multiple", m)); };
  auto divide = [](C x, C q) { return x.operate(operation<d>("divide", q)); };

  CHECK(divide(p, C(1)) == p);
  CHECK(divide(p, C(6)) == ramp<d>(2, 1));
  CHECK(divide(C(7), C(2)) == C(3));     // integer division truncates
  CHECK(divide(C(-7), C(2)) == C(-3));   // ... toward zero
  CHECK(divide(multiple(p, C(4)), C(4)) == p);  // multiple then divide round-trips

  C q(1);
  q[0] = 5;  // divide only the first component
  C expect = p;
  expect[0] = 12 / 5;
  CHECK(divide(p, q) == expect);
}

TEMPLATE_TEST_CASE("an operation can be stored and applied repeatedly", "[operation]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  const operation<d> right("shift", C(2));

  C p(0);
  for (int i = 0; i < 5; ++i) p = p.operate(right);
  CHECK(p == C(10));
  CHECK(C(1).operate(right) == C(3));  // same object, other operand
}

// ---- domain::operate -----------------------------------------------------------
TEMPLATE_TEST_CASE("domain operations act on both corners", "[operation][domain]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  C P = ramp<d>(4, 2), Q = ramp<d>(10, 4);
  domain<d> D(P, Q);
  C s = ramp<d>(1, 1);

  SECTION("shift") {
    operation<d> op("shift", s);
    domain<d> R = D.operate(op);
    CHECK(R.first() == P.operate(op));
    CHECK(R.last() == Q.operate(op));
    CHECK(R.extent() == D.extent());  // translation preserves shape
    CHECK(R.size() == D.size());
  }
  SECTION("multiple") {
    C m = ramp<d>(2, 1);
    operation<d> op("multiple", m);
    domain<d> R = D.operate(op);
    CHECK(R.first() == P.operate(op));
    CHECK(R.last() == Q.operate(op));
    CHECK(R.extent() == D.extent().operate(op));
  }
  SECTION("divide") {
    operation<d> op("divide", C(2));
    domain<d> R = D.operate(op);
    CHECK(R.first() == P.operate(op));
    CHECK(R.last() == Q.operate(op));
    CHECK(R.first() == ramp<d>(2, 1));
  }
  SECTION("original is unchanged") {
    D.operate(operation<d>("shift", s));
    D.operate(operation<d>("multiple", s));
    D.operate(operation<d>("divide", C(2)));
    CHECK(D.first() == P);
    CHECK(D.last() == Q);
  }
}

TEMPLATE_TEST_CASE("shifting a domain shifts its points", "[operation][domain]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> D(C(0), C(3));
  C s = ramp<d>(2, 5);
  operation<d> shift("shift", s);
  domain<d> R = D.operate(shift);

  // n is in D exactly when n+s is in the shifted domain, and the point sets correspond
  std::map<point_key<d>, int> shifted_points;
  D.for_each([&](const C& n) {
    CHECK(R.contains(n.operate(shift)));
    ++shifted_points[key(n.operate(shift))];
  });
  R.for_each([&](const C& n) { CHECK(shifted_points.count(key(n)) == 1); });
  CHECK(static_cast<long long>(shifted_points.size()) == R.size());
}

TEMPLATE_TEST_CASE("scaling a domain from the origin by k gives k^d times the points",
                   "[operation][domain]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> D(C(0), C(3));  // 3^d points
  operation<d> twice("multiple", C(2)), half("divide", C(2));
  CHECK(D.size() == ipow(3, d));
  CHECK(D.operate(twice).size() == ipow(2, d) * ipow(3, d));
  CHECK(D.operate(twice).operate(half) == D);  // round trip
}

// ---- domain::operate with several operations ----------------------------------
TEST_CASE("2D example: a domain and two shifted copies", "[operation][domain]") {
  using C = coordinate<2>;
  domain<2> D(C{0, 0}, C{4, 4});
  operation<2> stay("shift", {0, 0}), right("shift", {1, 0}), up("shift", {0, 2});

  CHECK(D.operate(right) == domain<2>(C{1, 0}, C{5, 4}));  // single operation, as before
  domain<2> U = D.operate(stay, right, up);
  CHECK(U.first() == C{0, 0});
  CHECK(U.last() == C{5, 6});
  CHECK(U == D.operate(stay).unite(D.operate(right)).unite(D.operate(up)));

  // opposite directions: [1,5)x[2,6) and [-1,3)x[0,4)
  CHECK(D.operate(operation<2>("shift", {1, 2}), operation<2>("shift", {-1, 0})) ==
        domain<2>(C{-1, 0}, C{5, 6}));
}

TEMPLATE_TEST_CASE("operate with several operations is the union of the single results",
                   "[operation][domain]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> D(C(2), C(7));
  operation<d> a("shift", ramp<d>(1, 1)), b("shift", ramp<d>(-3, 1)), c("multiple", C(2)),
      e("divide", C(2));

  // one operation: unchanged behaviour
  CHECK(D.operate(a) == domain<d>(D.first().operate(a), D.last().operate(a)));

  // two, three and four operations, mixing the kinds of operation
  CHECK(D.operate(a, b) == D.operate(a).unite(D.operate(b)));
  CHECK(D.operate(a, b, c) == D.operate(a).unite(D.operate(b)).unite(D.operate(c)));
  CHECK(D.operate(a, b, c, e) ==
        D.operate(a).unite(D.operate(b)).unite(D.operate(c)).unite(D.operate(e)));

  // the result encloses every single result
  domain<d> U = D.operate(a, b, c);
  for (const auto& op : {a, b, c}) CHECK(U.unite(D.operate(op)) == U);
}

TEMPLATE_TEST_CASE("the order and repetition of the operations do not matter",
                   "[operation][domain]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> D(C(0), C(5));
  operation<d> a("shift", ramp<d>(1, 2)), b("shift", ramp<d>(-2, 1)), c("multiple", C(3));

  CHECK(D.operate(a, b, c) == D.operate(c, b, a));
  CHECK(D.operate(a, b, c) == D.operate(b, a, c));
  CHECK(D.operate(a, a, a) == D.operate(a));
  CHECK(D.operate(a, b, a, b, c) == D.operate(a, b, c));
}

TEMPLATE_TEST_CASE("a domain and its shifted copy, as one call", "[operation][domain]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> D(C(0), C(10));
  operation<d> none("shift", C(0)), by3("shift", C(3));

  // "the smallest domain enclosing D and D shifted by v"
  CHECK(D.operate(none, by3) == D.unite(D.operate(by3)));
  CHECK(D.operate(none, by3).first() == C(0));
  CHECK(D.operate(none, by3).last() == C(13));
  CHECK(D.operate(none, by3).size() == ipow(13, d));
}

TEMPLATE_TEST_CASE("empty results contribute nothing to the union", "[operation][domain]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> D(C(1), C(3));
  operation<d> flip("multiple", C(-1)), right("shift", C(5));  // flip gives an empty (inverted) box

  CHECK(D.operate(flip).empty());
  CHECK(D.operate(flip, right) == D.operate(right));
  CHECK(D.operate(right, flip) == D.operate(right));
  CHECK(D.operate(flip, flip).empty());
}
