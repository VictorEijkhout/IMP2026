// Unit tests for domain_grid<d>.
#include <map>
#include <stdexcept>
#include "domain_grid.hpp"
#include "test_common.hpp"

TEMPLATE_TEST_CASE("domain grid number_of_grid_points", "[domain_grid]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  CHECK(domain_grid<d>(C(0), C(1)).number_of_grid_points() == 1);
  CHECK(domain_grid<d>(C(0), C(6)).number_of_grid_points() == ipow(6, d));
  CHECK(domain_grid<d>(C(2), C(5)).number_of_grid_points() == ipow(3, d));  // M offset
  CHECK(domain_grid<d>(C(-2), C(2)).number_of_grid_points() == ipow(4, d)); // negative M

  C N(3);
  N[0] = 7;  // extents 7, 3, 3, ...
  CHECK(domain_grid<d>(C(0), N).number_of_grid_points() == 7 * ipow(3, d - 1));
}

TEMPLATE_TEST_CASE("domain grid membership and iteration", "[domain_grid]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain_grid<d> G(C(2), C(5));

  CHECK(G.first() == C(2));
  CHECK(G.last() == C(5));
  CHECK(G.extent() == C(3));
  CHECK(G.contains(C(2)));  // M inclusive
  CHECK_FALSE(G.contains(C(5)));  // N exclusive
  CHECK_FALSE(G.contains(C(1)));

  std::map<point_key<d>, int> seen;
  G.for_each([&](const C& n) {
    CHECK(G.contains(n));
    ++seen[key(n)];
  });
  CHECK(static_cast<long long>(seen.size()) == G.number_of_grid_points());
  for (auto& kv : seen) CHECK(kv.second == 1);
}

TEMPLATE_TEST_CASE("domain grid requires M<N", "[domain_grid]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  CHECK_THROWS_AS(domain_grid<d>(C(3), C(3)), std::invalid_argument);
  CHECK_THROWS_AS(domain_grid<d>(C(5), C(2)), std::invalid_argument);
  if constexpr (d > 1) {
    C N(5);
    N[d - 1] = 0;  // fine in all dimensions but one
    CHECK_THROWS_AS(domain_grid<d>(C(0), N), std::invalid_argument);
  }
}
