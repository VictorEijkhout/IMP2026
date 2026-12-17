// MPI unit tests for parallel_domain_grid<d>; run under mpiexec with any number of ranks.
#include <mpi.h>
#include "parallel_domain_grid.hpp"
#include "test_common.hpp"

namespace {
int comm_size() { int n; MPI_Comm_size(MPI_COMM_WORLD, &n); return n; }
int comm_rank() { int r; MPI_Comm_rank(MPI_COMM_WORLD, &r); return r; }
long long sum_over_ranks(long long x) {
  long long s;
  MPI_Allreduce(&x, &s, 1, MPI_LONG_LONG, MPI_SUM, MPI_COMM_WORLD);
  return s;
}
}  // namespace

TEMPLATE_TEST_CASE("allocations add up to the size of the domain grid",
                   "[mpi][parallel_domain_grid]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain_grid<d> global(C(0), C(12));
  parallel_domain_grid<d> pg(MPI_COMM_WORLD, global);

  CHECK(static_cast<long long>(pg.data().size()) == pg.local_size());
  CHECK(sum_over_ranks(static_cast<long long>(pg.data().size())) ==
        global.number_of_grid_points());
}

TEMPLATE_TEST_CASE("allocations add up for an offset, anisotropic, uneven domain",
                   "[mpi][parallel_domain_grid]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  C M(-3), N(10);
  N[0] = 17;
  domain_grid<d> global(M, N);
  parallel_domain_grid<d> pg(MPI_COMM_WORLD, global);

  CHECK(sum_over_ranks(static_cast<long long>(pg.data().size())) ==
        global.number_of_grid_points());
}

TEMPLATE_TEST_CASE("processor grid comes from the cartesian communicator",
                   "[mpi][parallel_domain_grid]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  parallel_domain_grid<d> pg(MPI_COMM_WORLD, domain_grid<d>(C(0), C(8)));

  CHECK(pg.processors().number_of_processors() == comm_size());
  CHECK(pg.processors().contains(pg.my_coordinates()));

  int ndims, cart_size, cart_rank;
  MPI_Cartdim_get(pg.cartesian_communicator(), &ndims);
  MPI_Comm_size(pg.cartesian_communicator(), &cart_size);
  MPI_Comm_rank(pg.cartesian_communicator(), &cart_rank);
  CHECK(ndims == static_cast<int>(d));
  CHECK(cart_size == comm_size());
  CHECK(cart_rank == comm_rank());  // reorder=0 keeps the ranks

  int coords[d];
  MPI_Cart_coords(pg.cartesian_communicator(), cart_rank, static_cast<int>(d), coords);
  for (std::size_t i = 0; i < d; ++i) CHECK(coords[i] == pg.my_coordinates()[i]);
}

TEMPLATE_TEST_CASE("local domain is this process's block of the decomposition",
                   "[mpi][parallel_domain_grid]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain_grid<d> global(C(1), C(14));
  parallel_domain_grid<d> pg(MPI_COMM_WORLD, global);

  CHECK(pg.local_domain() == pg.distribution()[pg.my_coordinates()]);
  pg.local_domain().for_each([&](const C& n) {
    REQUIRE(global.contains(n));
    REQUIRE(pg.distribution().owner(n) == pg.my_coordinates());
  });
}

// The easily understood case: N = k*P, so every process owns k^d points.
TEMPLATE_TEST_CASE("N = k*P gives every process k^d points", "[mpi][parallel_domain_grid]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  const long long k = 3;

  // find out P by building a first grid, then size the domain as k*P
  parallel_domain_grid<d> probe(MPI_COMM_WORLD, domain_grid<d>(C(0), C(1000)));
  C P = probe.processors().size();
  domain_grid<d> global(C(0), P.multiple(C(k)));

  parallel_domain_grid<d> pg(MPI_COMM_WORLD, global);
  CHECK(pg.processors().size() == P);
  CHECK(pg.local_domain().extent() == C(k));
  CHECK(static_cast<long long>(pg.data().size()) == ipow(k, d));
  CHECK(sum_over_ranks(static_cast<long long>(pg.data().size())) ==
        ipow(k, d) * comm_size());
}

TEMPLATE_TEST_CASE("every point is owned by exactly one process",
                   "[mpi][parallel_domain_grid]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain_grid<d> global(C(0), C(6));
  parallel_domain_grid<d> pg(MPI_COMM_WORLD, global);

  // count[i] = how many processes own the i-th global point (lexicographic index)
  const long long n = global.number_of_grid_points();
  std::vector<long long> mine(n, 0), total(n, 0);
  pg.local_domain().for_each([&](const C& p) {
    long long idx = 0;
    for (std::size_t i = 0; i < d; ++i) idx = idx * 6 + p[i];
    ++mine[idx];
  });
  MPI_Allreduce(mine.data(), total.data(), static_cast<int>(n), MPI_LONG_LONG, MPI_SUM,
                MPI_COMM_WORLD);
  for (auto c : total) CHECK(c == 1);
}

TEMPLATE_TEST_CASE("more processes than points gives empty local domains",
                   "[mpi][parallel_domain_grid]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain_grid<d> global(C(0), C(1));  // a single point
  parallel_domain_grid<d> pg(MPI_COMM_WORLD, global);

  CHECK(sum_over_ranks(static_cast<long long>(pg.data().size())) == 1);
  CHECK(pg.data().size() <= 1);
}

TEST_CASE("data is writable and the object can be moved", "[mpi][parallel_domain_grid]") {
  using C = coordinate<2>;
  parallel_domain_grid<2> a(MPI_COMM_WORLD, domain_grid<2>(C(0), C(10)));
  for (auto& x : a.data()) x = comm_rank() + 1.0;
  const auto size = a.data().size();

  parallel_domain_grid<2> b(std::move(a));
  CHECK(b.data().size() == size);
  for (auto x : b.data()) CHECK(x == comm_rank() + 1.0);
}
