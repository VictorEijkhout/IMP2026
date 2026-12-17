// Unit tests for domain<d>.
#include <map>
#include "domain.hpp"
#include "test_common.hpp"

TEMPLATE_TEST_CASE("domain membership and size", "[domain]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> D(C(2), C(5));

  CHECK(D.first() == C(2));
  CHECK(D.last() == C(5));
  CHECK(D.extent() == C(3));
  CHECK(D.size() == ipow(3, d));
  CHECK_FALSE(D.empty());

  CHECK(D.contains(C(2)));  // lower bound inclusive
  CHECK(D.contains(C(4)));
  CHECK_FALSE(D.contains(C(5)));  // upper bound exclusive
  CHECK_FALSE(D.contains(C(1)));
  CHECK_FALSE(D.contains(C(7)));
  for (std::size_t i = 0; i < d; ++i) {  // outside in one dimension only
    C q(3);
    q[i] = 5;
    CHECK_FALSE(D.contains(q));
    q[i] = 1;
    CHECK_FALSE(D.contains(q));
  }
}

TEMPLATE_TEST_CASE("domain iteration", "[domain]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> D(C(2), C(5));

  std::map<point_key<d>, int> seen;
  D.for_each([&](const C& p) {
    CHECK(D.contains(p));
    ++seen[key(p)];
  });
  CHECK(static_cast<long long>(seen.size()) == D.size());
  for (auto& kv : seen) CHECK(kv.second == 1);
}

TEMPLATE_TEST_CASE("empty domains", "[domain]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain<d> E(C(3), C(3));
  CHECK(E.empty());
  CHECK(E.size() == 0);
  CHECK_FALSE(E.contains(C(3)));

  int visits = 0;
  E.for_each([&](const C&) { ++visits; });
  CHECK(visits == 0);

  domain<d> inverted(C(5), C(2));
  CHECK(inverted.empty());
  CHECK(E == inverted);
}
