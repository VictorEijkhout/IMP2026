#pragma once
#include <stdexcept>
#include "domain.hpp"

// The d-dimensional grid of points: all coordinates n with M <= n < N.
// Requires M < N (at least one point in every dimension).
template <std::size_t d>
class domain_grid {
public:
  using coord = coordinate<d>;

  domain_grid(const coord& M, const coord& N) : box_(M, N) {
    if (!(M < N))
      throw std::invalid_argument("domain grid needs M<N in every dimension");
  }

  const coord& first() const { return box_.first(); }  // M (inclusive)
  const coord& last() const { return box_.last(); }    // N (exclusive)
  coord extent() const { return box_.extent(); }
  long long number_of_grid_points() const { return box_.size(); }
  bool contains(const coord& n) const { return box_.contains(n); }
  const domain<d>& as_domain() const { return box_; }

  template <typename F>
  void for_each(F&& f) const { box_.for_each(f); }

private:
  domain<d> box_;
};
