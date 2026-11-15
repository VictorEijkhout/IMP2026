// Unit tests for decomposition<d>.
#include <map>
#include <stdexcept>
#include "decomposition.hpp"
#include "test_common.hpp"

namespace {
// The defining property of a decomposition of [0,N) over processors [0,P):
// sub domains are disjoint, lie inside [0,N), and cover it exactly.
template <std::size_t d>
void check_decomposition(const coordinate<d>& N, const coordinate<d>& P) {
  using C = coordinate<d>;
  decomposition<d> dec(N, P);
  domain<d> global(C(0), N);
  std::map<key_t<d>, int> count;
  long long total = 0;

  dec.for_each_processor([&](const C& p) {
    domain<d> sub = dec[p];
    total += sub.size();
    sub.for_each([&](const C& n) {
      REQUIRE(global.contains(n));
      REQUIRE(dec.owner(n) == p);
      ++count[key(n)];
    });
    for (std::size_t i = 0; i < d; ++i) {  // balanced: floor or ceil of N/P
      long long lo = N[i] / P[i], hi = (N[i] + P[i] - 1) / P[i];
      REQUIRE(sub.extent()[i] >= lo);
      REQUIRE(sub.extent()[i] <= hi);
    }
  });

  REQUIRE(total == global.size());
  REQUIRE(static_cast<long long>(count.size()) == global.size());
  for (auto& kv : count) REQUIRE(kv.second == 1);
}
}  // namespace

TEMPLATE_TEST_CASE("decomposition tiles the global domain", "[decomposition]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;

  SECTION("even split") { check_decomposition<d>(C(12), C(3)); }
  SECTION("uneven split") { check_decomposition<d>(C(10), C(3)); }
  SECTION("one point per processor") { check_decomposition<d>(C(7), C(7)); }
  SECTION("single processor") { check_decomposition<d>(C(5), C(1)); }
  SECTION("more processors than points") { check_decomposition<d>(C(3), C(5)); }
  SECTION("empty global domain") { check_decomposition<d>(C(0), C(2)); }
  SECTION("anisotropic") {
    C N(8), P(2);
    N[0] = 11; P[0] = 4;
    N[d - 1] = 5; P[d - 1] = 3;  // for d=1 this overrides dimension 0
    check_decomposition<d>(N, P);
  }
}

TEMPLATE_TEST_CASE("decomposition concrete blocks", "[decomposition]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  decomposition<d> dec(C(10), C(3));  // dimension 0: [0,3) [3,6) [6,10)

  C p0(0), p1(0), p2(0);
  p1[0] = 1;
  p2[0] = 2;
  CHECK(dec[p0].first()[0] == 0);
  CHECK(dec[p0].last()[0] == 3);
  CHECK(dec[p1].first()[0] == 3);
  CHECK(dec[p1].last()[0] == 6);
  CHECK(dec[p2].first()[0] == 6);
  CHECK(dec[p2].last()[0] == 10);
  CHECK(dec.global_domain() == domain<d>(C(0), C(10)));
  CHECK(dec.owner(C(9)) == C(2));
}

TEMPLATE_TEST_CASE("decomposition rejects bad input", "[decomposition]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  decomposition<d> dec(C(10), C(3));

  CHECK_THROWS_AS(dec[C(3)], std::out_of_range);    // processor outside grid
  CHECK_THROWS_AS(dec.owner(C(10)), std::out_of_range);  // point outside domain
  CHECK_THROWS_AS(decomposition<d>(C(10), C(0)), std::invalid_argument);
  CHECK_THROWS_AS(decomposition<d>(C(-1), C(2)), std::invalid_argument);
}
