#pragma once
#include <stdexcept>
#include "domain.hpp"

/// \file processor_grid.hpp
/// \brief The processor_grid<d> class: the grid of processors.

/// \brief The d-dimensional grid of processors: all coordinates `p` with `0 <= p < P`.
///
/// \tparam d the dimension
template <std::size_t d>
class processor_grid {
public:
  /// The coordinate type.
  using coord = coordinate<d>;

  /// A grid of `P` processors, `P[i]` in dimension `i`.
  /// \throws std::invalid_argument unless `P > 0` in every dimension.
  explicit processor_grid(const coord& P) : P_(P) {
    if (!(coord(0) < P))
      throw std::invalid_argument("processor grid needs P>0 in every dimension");
  }

  /// The grid dimensions `P`.
  const coord& size() const { return P_; }
  /// Total number of processors: the product of all components of `P`.
  long long number_of_processors() const { return P_.product(); }
  /// Whether `p` is a processor in this grid (`0 <= p < P`).
  bool contains(const coord& p) const { return p >= coord(0) && p < P_; }

  /// Call `f(p)` for every processor coordinate.
  template <typename F>
  void for_each(F&& f) const { domain<d>(coord(0), P_).for_each(f); }

private:
  coord P_;
};
