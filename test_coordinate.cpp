// Unit tests for coordinate<d>.
#include <format>
#include <string>
#include "test_common.hpp"

TEMPLATE_TEST_CASE("coordinate construction", "[coordinate]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  CHECK(C::dimension() == d);
  CHECK(C() == C(0));
  CHECK(C(3)[d - 1] == 3);
  CHECK(C(5).product() == ipow(5, d));
  CHECK(C(0).product() == 0);

  C i{1, 2, 3};  // extra values ignored, missing ones are 0
  CHECK(i[0] == 1);
  if constexpr (d >= 3) CHECK(i[2] == 3);
}

TEMPLATE_TEST_CASE("coordinate ordering", "[coordinate]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  C a(1), b(2);

  CHECK(a < b);
  CHECK_FALSE(b < a);
  CHECK_FALSE(a < a);  // strict
  CHECK(b > a);
  CHECK((a <= b && a >= a && a <= a));
  CHECK(a != b);

  if constexpr (d > 1) {
    C c(1);
    c[0] = 0;  // equal in all but one component
    CHECK_FALSE(c < a);
    CHECK_FALSE(a < c);
    CHECK(c <= a);

    C e = b;
    e[d - 1] = 0;  // smaller in one component, larger in the others
    CHECK_FALSE(e < a);
    CHECK_FALSE(a < e);
    CHECK_FALSE(e >= a);
  }
}

TEMPLATE_TEST_CASE("coordinate formatting", "[coordinate]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  std::string plain = "(", padded = "(";
  for (std::size_t i = 0; i < d; ++i) {
    plain += (i ? ",7" : "7");
    padded += (i ? ",007" : "007");
  }
  CHECK(std::format("{}", C(7)) == plain + ")");
  CHECK(std::format("{:03}", C(7)) == padded + ")");
}
