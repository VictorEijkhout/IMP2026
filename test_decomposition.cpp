// Unit tests for decomposition<d>.
#include <catch2/generators/catch_generators.hpp>
#include <map>
#include <stdexcept>
#include "decomposition.hpp"
#include "test_common.hpp"

namespace {
// The defining property of a decomposition of [M,N) over processors [0,P):
// sub domains are disjoint, lie inside [M,N), and cover it exactly.
template <std::size_t d>
void check_decomposition(const coordinate<d>& M, const coordinate<d>& N,
                         const coordinate<d>& P) {
  using C = coordinate<d>;
  domain_grid<d> points(M, N);
  processor_grid<d> procs(P);
  decomposition<d> dec(points, procs);
  std::map<point_key<d>, int> count;
  long long total = 0;

  procs.for_each([&](const C& p) {
    domain<d> sub = dec[p];
    total += sub.size();
    sub.for_each([&](const C& n) {
      REQUIRE(points.contains(n));
      REQUIRE(dec.owner(n) == p);
      ++count[key(n)];
    });
    for (std::size_t i = 0; i < d; ++i) {  // balanced: floor or ceil of n/P
      long long n = N[i] - M[i];
      REQUIRE(sub.extent()[i] >= n / P[i]);
      REQUIRE(sub.extent()[i] <= (n + P[i] - 1) / P[i]);
    }
  });

  REQUIRE(total == points.number_of_grid_points());
  REQUIRE(static_cast<long long>(count.size()) == points.number_of_grid_points());
  //VLE each grid point is owned by exactly one process
  for (auto& kv : count) REQUIRE(kv.second == 1);
}
}  // namespace

// The easily understood case: domain [0,N), processors [0,P), N = k*P.
// Every processor must own a k x k x ... x k block, namely [k*p, k*(p+1)).
TEMPLATE_TEST_CASE("N = k*P gives every processor a k^d block", "[decomposition]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  const long long k = GENERATE(1, 2, 5);
  const long long procs_per_dim = GENERATE(1, 3, 4);

  C P(procs_per_dim);
  C N(k * procs_per_dim);
  decomposition<d> dec(domain_grid<d>(C(0), N), processor_grid<d>(P));

  processor_grid<d>(P).for_each([&](const C& p) {
    domain<d> sub = dec[p];
    CHECK(sub.extent() == C(k));
    CHECK(sub.size() == ipow(k, d));
    for (std::size_t i = 0; i < d; ++i) {
      CHECK(sub.first()[i] == k * p[i]);
      CHECK(sub.last()[i] == k * (p[i] + 1));
    }
  });
}

TEMPLATE_TEST_CASE("decomposition tiles the domain grid", "[decomposition]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;

  SECTION("even split") { check_decomposition<d>(C(0), C(12), C(3)); }
  SECTION("uneven split") { check_decomposition<d>(C(0), C(10), C(3)); }
  SECTION("one point per processor") { check_decomposition<d>(C(0), C(7), C(7)); }
  SECTION("single processor") { check_decomposition<d>(C(0), C(5), C(1)); }
  SECTION("more processors than points") { check_decomposition<d>(C(0), C(3), C(5)); }
  SECTION("nonzero M") { check_decomposition<d>(C(3), C(14), C(4)); }
  SECTION("negative M") { check_decomposition<d>(C(-5), C(6), C(3)); }
  SECTION("anisotropic") {
    C N(8), P(2);
    N[0] = 11; P[0] = 4;
    N[d - 1] = 5; P[d - 1] = 3;  // for d=1 this overrides dimension 0
    check_decomposition<d>(C(0), N, P);
  }
}

TEMPLATE_TEST_CASE("decomposition concrete blocks", "[decomposition]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  // dimension 0: [0,10) over 3 processors -> [0,3) [3,6) [6,10)
  decomposition<d> dec(domain_grid<d>(C(0), C(10)), processor_grid<d>(C(3)));

  C p0(0), p1(0), p2(0);
  p1[0] = 1;
  p2[0] = 2;
  CHECK(dec[p0].first()[0] == 0);
  CHECK(dec[p0].last()[0] == 3);
  CHECK(dec[p1].first()[0] == 3);
  CHECK(dec[p1].last()[0] == 6);
  CHECK(dec[p2].first()[0] == 6);
  CHECK(dec[p2].last()[0] == 10);
  CHECK(dec.owner(C(9)) == C(2));
}

TEMPLATE_TEST_CASE("decomposition rejects bad input", "[decomposition]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  decomposition<d> dec(domain_grid<d>(C(2), C(10)), processor_grid<d>(C(3)));

  CHECK_THROWS_AS(dec[C(3)], std::out_of_range);         // processor outside grid
  CHECK_THROWS_AS(dec.owner(C(10)), std::out_of_range);  // point outside domain
  CHECK_THROWS_AS(dec.owner(C(1)), std::out_of_range);   // below M
}
