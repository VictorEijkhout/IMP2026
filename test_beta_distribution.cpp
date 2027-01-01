// MPI unit tests for beta_distribution<d>; run under mpiexec with any number of ranks.
#include <mpi.h>
#include "beta_distribution.hpp"
#include "test_common.hpp"

namespace {
long long sum_over_ranks(long long x) {
  long long s;
  MPI_Allreduce(&x, &s, 1, MPI_LONG_LONG, MPI_SUM, MPI_COMM_WORLD);
  return s;
}

template <std::size_t d>
int rank_of(const parallel_domain_grid<d>& G, const coordinate<d>& p) {
  int c[d], r;
  for (std::size_t i = 0; i < d; ++i) c[i] = static_cast<int>(p[i]);
  MPI_Cart_rank(G.cartesian_communicator(), c, &r);
  return r;
}

template <std::size_t d>
coordinate<d> coords_of_rank(const parallel_domain_grid<d>& G, int rank) {
  int c[d];
  MPI_Cart_coords(G.cartesian_communicator(), rank, static_cast<int>(d), c);
  coordinate<d> p;
  for (std::size_t i = 0; i < d; ++i) p[i] = c[i];
  return p;
}

// A shift vector with different entries per dimension: (1,2,3,...).
template <std::size_t d>
coordinate<d> ramp_shift(long long sign = 1) {
  coordinate<d> v;
  for (std::size_t i = 0; i < d; ++i) v[i] = sign * (static_cast<long long>(i) + 1);
  return v;
}
}  // namespace

TEMPLATE_TEST_CASE("zero shift: nothing is needed from other processes",
                   "[mpi][beta]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  parallel_domain_grid<d> G(MPI_COMM_WORLD, domain_grid<d>(C(0), C(12)));

  // the domains are disjoint, so shifting by 0 overlaps no other process
  beta_distribution<d> b(G, C(0));
  CHECK(b.empty());
  CHECK(b.size() == 0);
  CHECK(b.number_of_points() == 0);
}

TEMPLATE_TEST_CASE("zero shift with include_self: just my own domain",
                   "[mpi][beta]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  parallel_domain_grid<d> G(MPI_COMM_WORLD, domain_grid<d>(C(0), C(12)));
  int me;
  MPI_Comm_rank(G.cartesian_communicator(), &me);

  beta_distribution<d> b(G, C(0), /*include_self=*/true);
  if (G.local_domain().empty()) {
    CHECK(b.empty());
  } else {
    REQUIRE(b.size() == 1);
    CHECK(b.domains()[0] == G.local_domain());
    CHECK(b.owners()[0] == me);
  }
}

// N = k*P and a shift by exactly one block along dimension 0: what I need is
// precisely the domain of my neighbour in the +dimension-0 direction.
TEMPLATE_TEST_CASE("shift by one block: exactly the neighbour's domain",
                   "[mpi][beta]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  const long long k = 4;
  parallel_domain_grid<d> probe(MPI_COMM_WORLD, domain_grid<d>(C(0), C(1000)));
  const C P = probe.processors().size();
  parallel_domain_grid<d> G(MPI_COMM_WORLD, domain_grid<d>(C(0), multiplied(P, C(k))));

  C v(0);
  v[0] = k;
  beta_distribution<d> b(G, v);

  C neighbour = G.my_coordinates();
  neighbour[0] += 1;
  if (neighbour[0] < P[0]) {
    REQUIRE(b.size() == 1);
    CHECK(b.owners()[0] == rank_of(G, neighbour));
    CHECK(b.domains()[0] == G.distribution()[neighbour]);
    CHECK(b.number_of_points() == ipow(k, d));
  } else {
    CHECK(b.empty());  // shifted off the end of the global grid
  }
}

TEMPLATE_TEST_CASE("shift by half a block: a slab of the neighbour's domain",
                   "[mpi][beta]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  const long long k = 4, half = 2;
  parallel_domain_grid<d> probe(MPI_COMM_WORLD, domain_grid<d>(C(0), C(1000)));
  const C P = probe.processors().size();
  parallel_domain_grid<d> G(MPI_COMM_WORLD, domain_grid<d>(C(0), multiplied(P, C(k))));

  C v(0);
  v[0] = half;
  beta_distribution<d> b(G, v);  // my own overlap (the other half) is excluded

  C neighbour = G.my_coordinates();
  neighbour[0] += 1;
  if (neighbour[0] < P[0]) {
    REQUIRE(b.size() == 1);
    CHECK(b.owners()[0] == rank_of(G, neighbour));
    C expect_extent(k);
    expect_extent[0] = half;
    CHECK(b.domains()[0].extent() == expect_extent);
    CHECK(b.domains()[0].first()[0] == G.local_domain().last()[0]);
    CHECK(b.number_of_points() == half * ipow(k, d - 1));
  } else {
    CHECK(b.empty());
  }
}

TEMPLATE_TEST_CASE("pieces lie in the shifted domain and in their owner's domain, disjointly",
                   "[mpi][beta]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  parallel_domain_grid<d> G(MPI_COMM_WORLD, domain_grid<d>(C(0), C(13)));
  const C v = ramp_shift<d>();
  beta_distribution<d> b(G, v);
  const domain<d> shifted_domain = shifted(G.local_domain(), v);
  int me;
  MPI_Comm_rank(G.cartesian_communicator(), &me);

  REQUIRE(b.domains().size() == b.owners().size());
  for (std::size_t i = 0; i < b.size(); ++i) {
    const domain<d>& piece = b.domains()[i];
    int q = b.owners()[i];
    CHECK_FALSE(piece.empty());
    CHECK(q != me);
    CHECK(piece.intersect(shifted_domain) == piece);                              // inside D_p+v
    CHECK(piece.intersect(G.distribution()[coords_of_rank(G, q)]) == piece);  // inside D_q
    if (i > 0) CHECK(b.owners()[i - 1] < q);                               // increasing rank
    for (std::size_t j = i + 1; j < b.size(); ++j)
      CHECK(piece.intersect(b.domains()[j]).empty());                      // disjoint
  }
}

TEMPLATE_TEST_CASE("with include_self the pieces cover the shifted domain inside the grid",
                   "[mpi][beta]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  domain_grid<d> global(C(0), C(13));
  parallel_domain_grid<d> G(MPI_COMM_WORLD, global);

  for (long long sign : {1LL, -1LL}) {
    const C v = ramp_shift<d>(sign);
    beta_distribution<d> b(G, v, /*include_self=*/true);

    long long inside = 0;  // points of D_p+v that are points of the global grid
    shifted(G.local_domain(), v).for_each([&](const C& n) {
      if (global.contains(n)) ++inside;
    });
    CHECK(b.number_of_points() == inside);
  }
}

TEMPLATE_TEST_CASE("total communication volume is the same for v and -v",
                   "[mpi][beta]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  parallel_domain_grid<d> G(MPI_COMM_WORLD, domain_grid<d>(C(0), C(11)));
  const C v = ramp_shift<d>();
  const C minus_v = ramp_shift<d>(-1);

  // pairs (p,q) with D_p+v meeting D_q correspond to pairs (q,p) with D_q-v meeting D_p
  long long forward = sum_over_ranks(beta_distribution<d>(G, v).number_of_points());
  long long backward = sum_over_ranks(beta_distribution<d>(G, minus_v).number_of_points());
  CHECK(forward == backward);
}

TEMPLATE_TEST_CASE("a shift beyond the grid needs nothing", "[mpi][beta]", DIMS) {
  constexpr std::size_t d = TestType::value;
  using C = coordinate<d>;
  parallel_domain_grid<d> G(MPI_COMM_WORLD, domain_grid<d>(C(0), C(10)));
  beta_distribution<d> b(G, C(100), /*include_self=*/true);
  CHECK(b.empty());
}
