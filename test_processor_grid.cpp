// Unit tests for processor_grid<d>.
#include <map>
#include <stdexcept>
#include "processor_grid.hpp"
#include "test_common.hpp"

TEMPLATE_TEST_CASE("processor grid number_of_processors", "[processor_grid]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  CHECK(processor_grid<d>(C(1)).number_of_processors() == 1);
  CHECK(processor_grid<d>(C(4)).number_of_processors() == ipow(4, d));

  C P(2);
  P[0] = 5;  // product of mixed components: 5 * 2^(d-1)
  CHECK(processor_grid<d>(P).number_of_processors() == 5 * ipow(2, d - 1));
}

TEMPLATE_TEST_CASE("processor grid membership and iteration", "[processor_grid]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  processor_grid<d> G(C(3));

  CHECK(G.size() == C(3));
  CHECK(G.contains(C(0)));
  CHECK(G.contains(C(2)));
  CHECK_FALSE(G.contains(C(3)));
  CHECK_FALSE(G.contains(C(-1)));

  std::map<point_key<d>, int> seen;
  G.for_each([&](const C& p) {
    CHECK(G.contains(p));
    ++seen[key(p)];
  });
  CHECK(static_cast<long long>(seen.size()) == G.number_of_processors());
  for (auto& kv : seen) CHECK(kv.second == 1);
}

TEMPLATE_TEST_CASE("processor grid rejects empty grids", "[processor_grid]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  CHECK_THROWS_AS(processor_grid<d>(C(0)), std::invalid_argument);
  CHECK_THROWS_AS(processor_grid<d>(C(-2)), std::invalid_argument);
}
