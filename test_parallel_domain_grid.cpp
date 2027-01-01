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
  domain_grid<d> global(C(0), multiplied(P, C(k)));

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

// ---- operations ---------------------------------------------------------------
TEMPLATE_TEST_CASE("shift moves the global domain, the local domain and the data",
                   "[mpi][parallel_domain_grid][operation]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  C s(0);
  for (std::size_t i = 0; i < d; ++i) s[i] = static_cast<long long>(i) + 2;

  parallel_domain_grid<d> a(MPI_COMM_WORLD, domain_grid<d>(C(1), C(14)));
  for (auto& x : a.data()) x = comm_rank() + 0.5;
  parallel_domain_grid<d> b = a.shift(s);

  CHECK(b.global_grid().first() == shifted(a.global_grid().first(), s));
  CHECK(b.global_grid().last() == shifted(a.global_grid().last(), s));
  CHECK(b.processors().size() == a.processors().size());
  CHECK(b.my_coordinates() == a.my_coordinates());
  CHECK(b.local_domain() == shifted(a.local_domain(), s));
  CHECK(b.data() == a.data());  // same block sizes: data moves with the points
  CHECK(sum_over_ranks(static_cast<long long>(b.data().size())) ==
        b.global_grid().number_of_grid_points());
}

TEMPLATE_TEST_CASE("multiple scales the domain; blocks scale when N = k*P",
                   "[mpi][parallel_domain_grid][operation]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  parallel_domain_grid<d> probe(MPI_COMM_WORLD, domain_grid<d>(C(0), C(1000)));
  C P = probe.processors().size();

  parallel_domain_grid<d> a(MPI_COMM_WORLD, domain_grid<d>(C(0), multiplied(P, C(2))));
  parallel_domain_grid<d> b = a.multiple(C(3));

  CHECK(b.global_grid().last() == multiplied(P, C(6)));
  CHECK(b.processors().size() == P);
  CHECK(b.local_domain() == multiplied(a.local_domain(), C(3)));
  CHECK(b.local_domain().extent() == C(6));
  CHECK(static_cast<long long>(b.data().size()) == ipow(6, d));
  CHECK(sum_over_ranks(static_cast<long long>(b.data().size())) ==
        b.global_grid().number_of_grid_points());
}

TEMPLATE_TEST_CASE("divide shrinks the domain; blocks shrink when N = k*P",
                   "[mpi][parallel_domain_grid][operation]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  parallel_domain_grid<d> probe(MPI_COMM_WORLD, domain_grid<d>(C(0), C(1000)));
  C P = probe.processors().size();

  parallel_domain_grid<d> a(MPI_COMM_WORLD, domain_grid<d>(C(0), multiplied(P, C(4))));
  parallel_domain_grid<d> b = a.divide(C(2));

  CHECK(b.global_grid().last() == multiplied(P, C(2)));
  CHECK(b.local_domain() == divided(a.local_domain(), C(2)));
  CHECK(b.local_domain().extent() == C(2));
  CHECK(sum_over_ranks(static_cast<long long>(b.data().size())) ==
        b.global_grid().number_of_grid_points());
}

TEMPLATE_TEST_CASE("operations leave the original unchanged and reject empty results",
                   "[mpi][parallel_domain_grid][operation]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain_grid<d> global(C(0), C(9));
  parallel_domain_grid<d> a(MPI_COMM_WORLD, global);
  const auto local = a.local_domain();

  a.shift(C(5));
  a.multiple(C(2));
  a.divide(C(3));
  CHECK(a.global_grid().first() == C(0));
  CHECK(a.global_grid().last() == C(9));
  CHECK(a.local_domain() == local);

  // every rank throws, so the collective calls stay in step
  CHECK_THROWS_AS(a.multiple(C(0)), std::invalid_argument);  // M==N
  CHECK_THROWS_AS(a.divide(C(100)), std::invalid_argument);  // collapses to [0,0)
  CHECK_THROWS_AS(a.divide(C(0)), std::invalid_argument);    // division by zero
}
