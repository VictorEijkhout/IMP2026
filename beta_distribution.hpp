#pragma once
#include <mpi.h>
#include <vector>
#include "parallel_domain_grid.hpp"

/// \file beta_distribution.hpp
/// \brief The beta_distribution<d> class: per process, a list of domains.

/// \brief A *beta distribution*: every process stores a list of domains.
///
/// Here it records which parts of the other processes' domains a process needs
/// when the data is shifted. Given a parallel_domain_grid `G`, in which process
/// `p` owns the domain `D_p`, and a shift vector `v`:
///
///  - every process `p` forms `D_p` shifted by `v`;
///  - for every other process `q`, it intersects that with `D_q`;
///  - each non-empty intersection is appended to the list stored on `p`,
///    in order of increasing rank `q`.
///
/// The list is local: different processes hold different lists, possibly of
/// different lengths. Alongside each domain the rank of the process `q` that
/// owns it is kept (rank in the cartesian communicator of `G`), which is what
/// is needed to turn the list into communication.
///
/// With `include_self` the process itself (`q == p`) is also included, so the
/// pieces together cover all of `D_p` shifted by `v` that lies inside the global grid.
///
/// Construction is collective over the communicator of `G`.
///
/// \tparam d the dimension
template <std::size_t d>
class beta_distribution {
public:
  /// The coordinate type.
  using coord = coordinate<d>;

  /// \brief Compute the beta distribution of `G` shifted by `v` (collective).
  /// \param G the parallel domain grid
  /// \param v the shift vector
  /// \param include_self also intersect with this process's own domain `D_p`
  ///        (by default only the *other* processes are considered)
  beta_distribution(const parallel_domain_grid<d>& G, const coord& v,
                    bool include_self = false) {
    MPI_Comm comm = G.cartesian_communicator();
    int nprocs, me;
    MPI_Comm_size(comm, &nprocs);
    MPI_Comm_rank(comm, &me);

    // everybody needs everybody's domain: gather the corners (lower, then upper)
    const domain<d>& mine = G.local_domain();
    std::vector<long long> send(2 * d), all(static_cast<std::size_t>(nprocs) * 2 * d);
    for (std::size_t i = 0; i < d; ++i) {
      send[i] = mine.first()[i];
      send[d + i] = mine.last()[i];
    }
    MPI_Allgather(send.data(), static_cast<int>(2 * d), MPI_LONG_LONG, all.data(),
                  static_cast<int>(2 * d), MPI_LONG_LONG, comm);

    const domain<d> shifted = mine.operate(operation<d>("shift", v));
    for (int q = 0; q < nprocs; ++q) {
      if (q == me && !include_self) continue;
      coord lo, hi;
      for (std::size_t i = 0; i < d; ++i) {
        lo[i] = all[static_cast<std::size_t>(q) * 2 * d + i];
        hi[i] = all[static_cast<std::size_t>(q) * 2 * d + d + i];
      }
      domain<d> piece = shifted.intersect(domain<d>(lo, hi));
      if (!piece.empty()) {
        domains_.push_back(piece);
        owners_.push_back(q);
      }
    }
  }

  /// The domains in this process's list.
  const std::vector<domain<d>>& domains() const { return domains_; }
  /// For each domain in the list, the rank of the process that owns it.
  const std::vector<int>& owners() const { return owners_; }
  /// Number of domains in the list.
  std::size_t size() const { return domains_.size(); }
  /// Whether the list is empty.
  bool empty() const { return domains_.empty(); }
  /// Total number of points in all domains of the list.
  long long number_of_points() const {
    long long n = 0;
    for (const auto& D : domains_) n += D.size();
    return n;
  }

private:
  std::vector<domain<d>> domains_;
  std::vector<int> owners_;
};
