// Unit tests for domain<d>::intersect: a domain and a shifted copy of itself, and more.
#include <map>
#include "domain.hpp"
#include "test_common.hpp"

namespace {
// Domain [lo,hi) with the same bounds in every dimension.
template <std::size_t d>
domain<d> cube(long long lo, long long hi) {
  return domain<d>(coordinate<d>(lo), coordinate<d>(hi));
}
}  // namespace

TEST_CASE("2D example: a square and its shifted copy", "[intersection]") {
  using C = coordinate<2>;
  domain<2> D(C{0, 0}, C{4, 4});
  domain<2> S = shifted(D, coordinate<2>{1, 2});  // [1,5) x [2,6)

  domain<2> I = D.intersect(S);
  CHECK(I.first() == C{1, 2});
  CHECK(I.last() == C{4, 4});
  CHECK(I.size() == 3 * 2);
  CHECK((D & S) == I);  // operator form
}

TEMPLATE_TEST_CASE("intersection with itself and with the empty domain",
                   "[intersection]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> D = cube<d>(2, 7);

  CHECK(D.intersect(D) == D);
  CHECK(D.intersect(shifted(D, C(0))) == D);

  domain<d> E(C(3), C(3));  // empty
  CHECK(D.intersect(E).empty());
  CHECK(E.intersect(D).empty());
}

TEMPLATE_TEST_CASE("domain and a shifted copy: overlapping", "[intersection]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> D = cube<d>(0, 10);

  SECTION("shift by 3 in every dimension") {
    domain<d> I = D.intersect(shifted(D, C(3)));
    CHECK(I.first() == C(3));
    CHECK(I.last() == C(10));
    CHECK(I.size() == ipow(7, d));
  }
  SECTION("negative shift") {
    domain<d> I = D.intersect(shifted(D, C(-4)));
    CHECK(I.first() == C(0));
    CHECK(I.last() == C(6));
    CHECK(I.size() == ipow(6, d));
  }
  SECTION("shift in one dimension only") {
    C s(0);
    s[d - 1] = 4;
    domain<d> I = D.intersect(shifted(D, s));
    CHECK(I.size() == ipow(10, d - 1) * 6);
    CHECK(I.first()[d - 1] == 4);
    CHECK(I.last()[d - 1] == 10);
    for (std::size_t i = 0; i + 1 < d; ++i) {  // other dimensions untouched
      CHECK(I.first()[i] == 0);
      CHECK(I.last()[i] == 10);
    }
  }
  SECTION("the intersection is the overlap extent per dimension") {
    C s = C(1);
    for (std::size_t i = 0; i < d; ++i) s[i] = static_cast<long long>(i) + 1;  // 1,2,3
    domain<d> I = D.intersect(shifted(D, s));
    for (std::size_t i = 0; i < d; ++i) CHECK(I.extent()[i] == 10 - s[i]);
  }
}

TEMPLATE_TEST_CASE("domain and a shifted copy: not overlapping", "[intersection]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> D = cube<d>(0, 5);

  CHECK(D.intersect(shifted(D, C(5))).empty());   // touching: upper bound is exclusive
  CHECK(D.intersect(shifted(D, C(9))).empty());   // far apart
  CHECK(D.intersect(shifted(D, C(-5))).empty());
  CHECK(D.intersect(shifted(D, C(4))).size() == 1);  // overlap in a single point

  C s(0);
  s[0] = 5;  // separated in one dimension is enough
  CHECK(D.intersect(shifted(D, s)).empty());
}

TEMPLATE_TEST_CASE("intersection is commutative and contained in both operands",
                   "[intersection]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> A = cube<d>(0, 8);
  C s(2);
  s[0] = -3;
  domain<d> B = shifted(A, s);
  domain<d> I = A.intersect(B);

  CHECK(I == B.intersect(A));
  CHECK(I.size() <= A.size());
  CHECK(I.size() <= B.size());
  CHECK(I.intersect(A) == I);  // idempotent / subset
  CHECK(I.intersect(B) == I);
}

TEMPLATE_TEST_CASE("intersection contains exactly the common points", "[intersection]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> A = cube<d>(0, 6);
  C s(0);
  for (std::size_t i = 0; i < d; ++i) s[i] = static_cast<long long>(i) + 2;  // 2,3,4
  domain<d> B = shifted(A, s);
  domain<d> I = A.intersect(B);

  // check every point of a box that covers both domains
  domain<d> box(C(-1), C(12));
  long long common = 0;
  box.for_each([&](const C& n) {
    bool in_both = A.contains(n) && B.contains(n);
    REQUIRE(I.contains(n) == in_both);
    if (in_both) ++common;
  });
  CHECK(common == I.size());
}

TEMPLATE_TEST_CASE("intersection of a domain with a sub domain, and of three domains",
                   "[intersection]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> big = cube<d>(0, 10);
  domain<d> inner = cube<d>(2, 5);
  CHECK(big.intersect(inner) == inner);

  domain<d> A = cube<d>(0, 8);
  domain<d> B = shifted(A, C(2));
  domain<d> Cc = shifted(A, C(4));
  CHECK(A.intersect(B).intersect(Cc) == A.intersect(B.intersect(Cc)));  // associative
  CHECK(A.intersect(B).intersect(Cc).first() == C(4));
  CHECK(A.intersect(B).intersect(Cc).last() == C(8));
}
