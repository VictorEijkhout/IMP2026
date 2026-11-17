#pragma once
#include <stdexcept>
#include "domain_grid.hpp"
#include "processor_grid.hpp"

// Block distribution of a domain_grid over a processor_grid.
// In each dimension i, the n_i = N_i - M_i points are split over P_i
// processors as evenly as possible: processor k owns
//   [M + k*n/P, M + (k+1)*n/P)   (integer division),
// so block sizes differ by at most one and the blocks tile [M,N) exactly.
template <std::size_t d>
class decomposition {
public:
  using coord = coordinate<d>;

  decomposition(const domain_grid<d>& points, const processor_grid<d>& procs)
      : points_(points), procs_(procs) {}

  const domain_grid<d>& points() const { return points_; }
  const processor_grid<d>& processors() const { return procs_; }

  // The sub domain of processor p (requires p in the processor grid).
  domain<d> operator[](const coord& p) const {
    if (!procs_.contains(p))
      throw std::out_of_range("processor coordinate outside grid");
    const coord& M = points_.first();
    const coord n = points_.extent();
    const coord& P = procs_.size();
    coord lo, hi;
    for (std::size_t i = 0; i < d; ++i) {
      lo[i] = M[i] + p[i] * n[i] / P[i];
      hi[i] = M[i] + (p[i] + 1) * n[i] / P[i];
    }
    return domain<d>(lo, hi);
  }

  // The processor owning grid point g (requires g in the domain grid).
  coord owner(const coord& g) const {
    if (!points_.contains(g))
      throw std::out_of_range("point outside domain grid");
    const coord n = points_.extent();
    const coord& P = procs_.size();
    coord p;
    for (std::size_t i = 0; i < d; ++i) {
      // largest k with k*n/P <= g-M  <=>  k = floor(((g-M+1)*P - 1) / n)
      p[i] = ((g[i] - points_.first()[i] + 1) * P[i] - 1) / n[i];
    }
    return p;
  }

private:
  domain_grid<d> points_;
  processor_grid<d> procs_;
};
