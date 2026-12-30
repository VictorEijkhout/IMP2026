#pragma once
#include <stdexcept>
#include "domain_grid.hpp"
#include "processor_grid.hpp"

/// \file decomposition.hpp
/// \brief The decomposition<d> class: block distribution of a grid over processors.

/// \brief Block distribution of a domain_grid over a processor_grid.
///
/// In each dimension `i`, the `n_i = N_i - M_i` points are split over `P_i`
/// processors as evenly as possible: processor `k` owns
/// \f$ [M + \lfloor k n / P \rfloor,\; M + \lfloor (k+1) n / P \rfloor) \f$
/// (integer division). Block sizes therefore differ by at most one, and the
/// blocks tile `[M,N)` exactly: every grid point has exactly one owner. If
/// `N = k*P` every processor owns a `k x k x ... x k` block. When there are
/// more processors than points in some dimension, some blocks are empty.
///
/// \tparam d the dimension
template <std::size_t d>
class decomposition {
public:
  /// The coordinate type.
  using coord = coordinate<d>;

  /// Distribute `points` over `procs`.
  decomposition(const domain_grid<d>& points, const processor_grid<d>& procs)
      : points_(points), procs_(procs) {}

  /// The global grid being distributed.
  const domain_grid<d>& points() const { return points_; }
  /// The processor grid it is distributed over.
  const processor_grid<d>& processors() const { return procs_; }

  /// The sub domain owned by processor `p`.
  /// \throws std::out_of_range if `p` is not in the processor grid.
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

  /// The coordinate of the processor that owns grid point `g`.
  /// \throws std::out_of_range if `g` is not in the domain grid.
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
