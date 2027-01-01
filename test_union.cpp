// Unit tests for domain<d>::unite: the smallest domain enclosing a domain and its shifted copy.
#include "domain.hpp"
#include "test_common.hpp"

namespace {
// Domain [lo,hi) with the same bounds in every dimension.
template <std::size_t d>
domain<d> cube(long long lo, long long hi) {
  return domain<d>(coordinate<d>(lo), coordinate<d>(hi));
}
}  // namespace

TEST_CASE("2D example: a square and its diagonally shifted copy", "[union]") {
  using C = coordinate<2>;
  domain<2> D(C{0, 0}, C{4, 4});
  domain<2> U = D.unite(shifted(D, coordinate<2>{1, 2}));  // D and [1,5) x [2,6)

  CHECK(U.first() == C{0, 0});
  CHECK(U.last() == C{5, 6});
  CHECK(U.size() == 5 * 6);  // the bounding box: more than the 2*16-6 points in the true union
  CHECK((D | shifted(D, coordinate<2>{1, 2})) == U);  // operator form
}

TEMPLATE_TEST_CASE("union with itself and with the empty domain", "[union]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> D = cube<d>(2, 7);

  CHECK(D.unite(D) == D);
  CHECK(D.unite(shifted(D, C(0))) == D);

  domain<d> E(C(-50), C(-50));  // empty, far away: must not enlarge the union
  CHECK(D.unite(E) == D);
  CHECK(E.unite(D) == D);
  CHECK(E.unite(E).empty());
}

TEMPLATE_TEST_CASE("domain and a shifted copy", "[union]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> D = cube<d>(0, 10);

  SECTION("positive shift in every dimension") {
    domain<d> U = D.unite(shifted(D, C(3)));
    CHECK(U.first() == C(0));
    CHECK(U.last() == C(13));
    CHECK(U.size() == ipow(13, d));
  }
  SECTION("negative shift") {
    domain<d> U = D.unite(shifted(D, C(-4)));
    CHECK(U.first() == C(-4));
    CHECK(U.last() == C(10));
    CHECK(U.size() == ipow(14, d));
  }
  SECTION("shift in one dimension only: that dimension grows, the others do not") {
    C s(0);
    s[d - 1] = 4;
    domain<d> U = D.unite(shifted(D, s));
    CHECK(U.size() == ipow(10, d - 1) * 14);
    CHECK(U.last()[d - 1] == 14);
    for (std::size_t i = 0; i + 1 < d; ++i) {
      CHECK(U.first()[i] == 0);
      CHECK(U.last()[i] == 10);
    }
  }
  SECTION("mixed signs: per dimension the extent grows by |s|") {
    C s(0);
    for (std::size_t i = 0; i < d; ++i) s[i] = (i % 2 == 0 ? 1 : -1) * (static_cast<long long>(i) + 1);
    domain<d> U = D.unite(shifted(D, s));
    for (std::size_t i = 0; i < d; ++i) {
      long long a = s[i] < 0 ? -s[i] : s[i];
      CHECK(U.extent()[i] == 10 + a);
    }
  }
  SECTION("non-overlapping copy: the union spans the gap") {
    domain<d> U = D.unite(shifted(D, C(20)));  // [0,10) and [20,30)
    CHECK(U.first() == C(0));
    CHECK(U.last() == C(30));
    CHECK(U.size() == ipow(30, d));
  }
}

TEMPLATE_TEST_CASE("the union encloses both operands and is the smallest such domain",
                   "[union]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> A = cube<d>(0, 6);
  C s(0);
  for (std::size_t i = 0; i < d; ++i) s[i] = static_cast<long long>(i) + 2;  // 2,3,4
  domain<d> B = shifted(A, s);
  domain<d> U = A.unite(B);

  // encloses: every point of A and B is in U
  A.for_each([&](const C& n) { REQUIRE(U.contains(n)); });
  B.for_each([&](const C& n) { REQUIRE(U.contains(n)); });

  // smallest: U touches A or B at every face, i.e. shrinking any face loses a point
  for (std::size_t i = 0; i < d; ++i) {
    domain<d> smaller_lo(shifted(U.first(), [&] { C e(0); e[i] = 1; return e; }()), U.last());
    domain<d> smaller_hi(U.first(), shifted(U.last(), [&] { C e(0); e[i] = -1; return e; }()));
    bool lo_needed = false, hi_needed = false;
    A.for_each([&](const C& n) { lo_needed |= !smaller_lo.contains(n); hi_needed |= !smaller_hi.contains(n); });
    B.for_each([&](const C& n) { lo_needed |= !smaller_lo.contains(n); hi_needed |= !smaller_hi.contains(n); });
    CHECK(lo_needed);
    CHECK(hi_needed);
  }
}

TEMPLATE_TEST_CASE("union is commutative, associative and idempotent; it contains the intersection",
                   "[union]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> A = cube<d>(0, 8);
  C s(2);
  s[0] = -3;
  domain<d> B = shifted(A, s);
  domain<d> Cc = shifted(A, C(5));

  CHECK(A.unite(B) == B.unite(A));
  CHECK(A.unite(B).unite(Cc) == A.unite(B.unite(Cc)));
  CHECK(A.unite(B).unite(B) == A.unite(B));
  CHECK(A.unite(B).intersect(A) == A);  // absorption
  CHECK(A.unite(B).size() >= A.size());
  CHECK(A.unite(B).size() >= B.size());

  // the intersection lies inside the union
  domain<d> I = A.intersect(B);
  CHECK(A.unite(B).intersect(I) == I);
  // |A u B| >= |A| + |B| - |A n B|  (the bounding box is at least the true union)
  CHECK(A.unite(B).size() >= A.size() + B.size() - I.size());
}

TEMPLATE_TEST_CASE("a domain containing the other is its own union", "[union]", DIMS) {
  constexpr std::size_t d = TestType::value;
  domain<d> big = cube<d>(0, 10);
  domain<d> inner = cube<d>(2, 5);
  CHECK(big.unite(inner) == big);
  CHECK(inner.unite(big) == big);
}
