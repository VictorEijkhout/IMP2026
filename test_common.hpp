// Shared helpers for the Catch2 tests, which run for d = 1, 2, 3.
#pragma once
#include <array>
#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <type_traits>
#include "coordinate.hpp"
#include "operation.hpp"

template <std::size_t d>
using dim = std::integral_constant<std::size_t, d>;
using dim1 = dim<1>;
using dim2 = dim<2>;
using dim3 = dim<3>;
#define DIMS dim1, dim2, dim3

template <std::size_t d>
using point_key = std::array<long long, d>;

// Map key for a coordinate, usable in std::map.
template <std::size_t d>
point_key<d> key(const coordinate<d>& c) {
  point_key<d> k;
  for (std::size_t i = 0; i < d; ++i) k[i] = c[i];
  return k;
}

inline long long ipow(long long b, std::size_t e) {
  long long r = 1;
  while (e--) r *= b;
  return r;
}

// Shorthands for applying an operation to a coordinate or a domain (anything with operate()).
template <typename T, std::size_t d>
T shifted(const T& x, const coordinate<d>& amount) {
  return x.operate(operation<d>("shift", amount));
}
template <typename T, std::size_t d>
T multiplied(const T& x, const coordinate<d>& amount) {
  return x.operate(operation<d>("multiple", amount));
}
template <typename T, std::size_t d>
T divided(const T& x, const coordinate<d>& amount) {
  return x.operate(operation<d>("divide", amount));
}
