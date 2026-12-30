#pragma once
#include <mpi.h>
#include <utility>
#include <vector>
#include "decomposition.hpp"

/// \file parallel_domain_grid.hpp
/// \brief The parallel_domain_grid<d> class: a domain_grid distributed over MPI processes.

/// \brief A domain_grid distributed over the processes of an MPI communicator.
///
/// Construction (collective over the communicator):
///  1. `MPI_Dims_create` + `MPI_Cart_create` make a d-dimensional cartesian
///     communicator out of the given communicator;
///  2. a processor_grid is made from the dimensions of that communicator;
///  3. a decomposition of the global domain_grid over that processor grid
///     gives this process's local domain (empty if there are more processes
///     than points in some dimension);
///  4. every process allocates a `std::vector<double>` with one entry per local point.
///
/// The object owns its cartesian communicator: it is movable but not copyable.
/// The geometric operations shift(), multiple() and divide() return a new
/// parallel_domain_grid over the same processor grid.
///
/// \tparam d the dimension
template <std::size_t d>
class parallel_domain_grid {
public:
  /// The coordinate type.
  using coord = coordinate<d>;

  /// Distribute `global` over the processes of `comm` (collective).
  parallel_domain_grid(MPI_Comm comm, const domain_grid<d>& global)
      : cart_(make_cartesian(comm)),
        procs_(grid_of(cart_)),
        dec_(global, procs_),
        my_coords_(coords_of(cart_)),
        local_(dec_[my_coords_]),
        data_(static_cast<std::size_t>(local_.size())) {}

  /// Not copyable: the cartesian communicator has a single owner.
  parallel_domain_grid(const parallel_domain_grid&) = delete;
  parallel_domain_grid& operator=(const parallel_domain_grid&) = delete;
  /// Move: takes over the communicator and the data.
  parallel_domain_grid(parallel_domain_grid&& o) noexcept
      : cart_(std::exchange(o.cart_, MPI_COMM_NULL)),
        procs_(o.procs_), dec_(o.dec_), my_coords_(o.my_coords_),
        local_(o.local_), data_(std::move(o.data_)) {}
  /// Frees the cartesian communicator.
  ~parallel_domain_grid() {
    if (cart_ != MPI_COMM_NULL) MPI_Comm_free(&cart_);
  }

  /// The cartesian communicator (owned by this object).
  MPI_Comm cartesian_communicator() const { return cart_; }
  /// The processor grid, with the dimensions of the cartesian communicator.
  const processor_grid<d>& processors() const { return procs_; }
  /// The decomposition of the global grid over the processor grid.
  const decomposition<d>& distribution() const { return dec_; }
  /// The global grid of points.
  const domain_grid<d>& global_grid() const { return dec_.points(); }
  /// This process's coordinate in the processor grid.
  const coord& my_coordinates() const { return my_coords_; }
  /// The points owned by this process (possibly empty).
  const domain<d>& local_domain() const { return local_; }
  /// Number of points owned by this process; equals `data().size()`.
  long long local_size() const { return local_.size(); }

  /// \name Geometric operations
  /// Each returns a **new** parallel_domain_grid whose global domain has the
  /// operation applied to both corners, distributed over the same processor
  /// grid. They are collective: every process of the communicator must call
  /// them. As for domain_grid, the result must still satisfy `M < N`, so a
  /// multiple by zero or a negative number, or a divide that collapses the
  /// domain, throws `std::invalid_argument` (on every process).
  ///
  /// shift() keeps the block sizes, so the data moves along with the points;
  /// multiple() and divide() change the sizes, so their result is freshly allocated.
  /// @{

  /// Translate the global domain by `s`; the data is carried along.
  parallel_domain_grid shift(const coord& s) const {
    parallel_domain_grid r(cart_, transformed(&coord::shift, s));
    r.data_ = data_;
    return r;
  }
  /// Scale the global domain by `m`; the data is freshly allocated.
  parallel_domain_grid multiple(const coord& m) const {
    return parallel_domain_grid(cart_, transformed(&coord::multiple, m));
  }
  /// Divide the global domain by `q`; the data is freshly allocated.
  parallel_domain_grid divide(const coord& q) const {
    return parallel_domain_grid(cart_, transformed(&coord::divide, q));
  }
  /// @}

  /// This process's values: one `double` per local point.
  std::vector<double>& data() { return data_; }
  /// \copydoc data()
  const std::vector<double>& data() const { return data_; }

private:
  domain_grid<d> transformed(coord (coord::*op)(const coord&) const, const coord& arg) const {
    const domain_grid<d>& g = global_grid();
    return domain_grid<d>((g.first().*op)(arg), (g.last().*op)(arg));
  }

  static MPI_Comm make_cartesian(MPI_Comm comm) {
    int nprocs;
    MPI_Comm_size(comm, &nprocs);
    int dims[d], periods[d];
    for (std::size_t i = 0; i < d; ++i) dims[i] = periods[i] = 0;
    MPI_Dims_create(nprocs, static_cast<int>(d), dims);
    MPI_Comm cart;
    MPI_Cart_create(comm, static_cast<int>(d), dims, periods, /*reorder=*/0, &cart);
    return cart;
  }
  static processor_grid<d> grid_of(MPI_Comm cart) {
    int dims[d], periods[d], c[d];
    MPI_Cart_get(cart, static_cast<int>(d), dims, periods, c);
    coord P;
    for (std::size_t i = 0; i < d; ++i) P[i] = dims[i];
    return processor_grid<d>(P);
  }
  static coord coords_of(MPI_Comm cart) {
    int dims[d], periods[d], c[d];
    MPI_Cart_get(cart, static_cast<int>(d), dims, periods, c);
    coord p;
    for (std::size_t i = 0; i < d; ++i) p[i] = c[i];
    return p;
  }

  MPI_Comm cart_;  // declaration order = initialization order
  processor_grid<d> procs_;
  decomposition<d> dec_;
  coord my_coords_;
  domain<d> local_;
  std::vector<double> data_;
};
