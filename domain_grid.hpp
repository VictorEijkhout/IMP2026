#pragma once
#include <stdexcept>
#include "domain.hpp"

/// \file domain_grid.hpp
/// \brief The domain_grid<d> class: the global grid of points to be distributed.

/// \brief The d-dimensional grid of points: all coordinates `n` with `M <= n < N`.
///
/// Unlike domain, a domain_grid is never empty: it requires `M < N`.
///
/// \tparam d the dimension
template <std::size_t d>
class domain_grid {
public:
  /// The coordinate type.
  using coord = coordinate<d>;

  /// The grid `M <= n < N`.
  /// \throws std::invalid_argument unless `M < N` in every dimension.
  domain_grid(const coord& M, const coord& N) : box_(M, N) {
    if (!(M < N))
      throw std::invalid_argument("domain grid needs M<N in every dimension");
  }

  /// The lower corner `M` (inclusive).
  const coord& first() const { return box_.first(); }
  /// The upper corner `N` (exclusive).
  const coord& last() const { return box_.last(); }
  /// Number of points per dimension.
  coord extent() const { return box_.extent(); }
  /// Total number of grid points: the product of the extents.
  long long number_of_grid_points() const { return box_.size(); }
  /// Whether `n` is a point of the grid.
  bool contains(const coord& n) const { return box_.contains(n); }
  /// The grid as a plain domain.
  const domain<d>& as_domain() const { return box_; }

  /// Call `f(n)` for every grid point, last index fastest.
  template <typename F>
  void for_each(F&& f) const { box_.for_each(f); }

private:
  domain<d> box_;
};
