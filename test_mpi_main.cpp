// Catch2 main for the MPI tests: MPI is initialized around the test session.
// Run with e.g. `mpiexec -n 4 ./tests_mpi`; every rank runs every test.
#include <catch2/catch_session.hpp>
#include <catch2/catch_config.hpp>
#include <mpi.h>

int main(int argc, char** argv) {
  MPI_Init(&argc, &argv);
  int result;
  {
    Catch::Session session;
    // Tests contain collective MPI calls, so all ranks must run them in the
    // same order: Catch2's default random order is seeded per rank.
    session.configData().runOrder = Catch::TestRunOrder::Declared;
    result = session.applyCommandLine(argc, argv);
    if (result == 0) result = session.run();
  }
  MPI_Finalize();
  return result;
}
