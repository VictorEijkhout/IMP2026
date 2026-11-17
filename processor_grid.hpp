#pragma once
#include <stdexcept>
#include "domain.hpp"

// The d-dimensional grid of processors: all coordinates p with 0 <= p < P.
template <std::size_t d>
class processor_grid {
public:
  using coord = coordinate<d>;

  explicit processor_grid(const coord& P) : P_(P) {
    if (!(coord(0) < P))
      throw std::invalid_argument("processor grid needs P>0 in every dimension");
  }

  const coord& size() const { return P_; }
  long long number_of_processors() const { return P_.product(); }
  bool contains(const coord& p) const { return p >= coord(0) && p < P_; }

  // Call f(p) for every processor coordinate.
  template <typename F>
  void for_each(F&& f) const { domain<d>(coord(0), P_).for_each(f); }

private:
  coord P_;
};
