#include <stdlib.h>
#include <stdio.h>
#include <limits.h>

#include <mpi.h>

// acx_mpi_job_count=2

int main(int argc, char **argv) {

  // init mpi
  MPI_Init(&argc, &argv);

  int comm_rank, comm_size;
  MPI_Comm_rank(MPI_COMM_WORLD, &comm_rank);
  MPI_Comm_size(MPI_COMM_WORLD, &comm_size);

  if (comm_size != 2) {
    fputs("wrong number of processes\n", stderr);
    MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
  }

  if (comm_rank == 0) {

    {
      unsigned char send_data[2] = {0, UCHAR_MAX};
      unsigned char recv_data[2] = {13, 13};
      MPI_Reduce(
        send_data, recv_data, 2, MPI_UNSIGNED_CHAR, MPI_MIN, 0, MPI_COMM_WORLD);

      if ((recv_data[0] != 0) || (recv_data[1] != 0)) {
        fprintf(
          stderr, "ERROR in MPI_Reduce (MPI_UNSIGNED_CHAR): "
          "recv_data = [%lu; %lu] (expected [0,0])\n",
          recv_data[0], recv_data[1]);
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
      }
    }
    {
      unsigned int send_data[2] = {0, UINT_MAX};
      unsigned int recv_data[2] = {13, 13};
      MPI_Reduce(
        send_data, recv_data, 2, MPI_UNSIGNED, MPI_MIN, 0, MPI_COMM_WORLD);

      if ((recv_data[0] != 0) || (recv_data[1] != 0)) {
        fprintf(
          stderr, "ERROR in MPI_Reduce (MPI_UNSIGNED): "
          "recv_data = [%lu; %lu] (expected [0,0])\n",
          recv_data[0], recv_data[1]);
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
      }
    }
    {
      unsigned long send_data[2] = {0, ULONG_MAX};
      unsigned long recv_data[2] = {13, 13};
      MPI_Reduce(
        send_data, recv_data, 2, MPI_UNSIGNED_LONG, MPI_MIN, 0, MPI_COMM_WORLD);

      if ((recv_data[0] != 0) || (recv_data[1] != 0)) {
        fprintf(
          stderr, "ERROR in MPI_Reduce (MPI_UNSIGNED_LONG): "
          "recv_data = [%lu; %lu] (expected [0,0])\n",
          recv_data[0], recv_data[1]);
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
      }
    }

  } else {

    {
      unsigned char send_data[2] = {UCHAR_MAX, 0};
      unsigned char recv_data[2] = {13, 13};
      MPI_Reduce(
        send_data, recv_data, 2, MPI_UNSIGNED_CHAR, MPI_MIN, 0, MPI_COMM_WORLD);
    }
    {
      unsigned int send_data[2] = {UINT_MAX, 0};
      unsigned int recv_data[2] = {13, 13};
      MPI_Reduce(
        send_data, recv_data, 2, MPI_UNSIGNED, MPI_MIN, 0, MPI_COMM_WORLD);
    }
    {
      unsigned long send_data[2] = {ULONG_MAX, 0};
      unsigned long recv_data[2] = {13, 13};
      MPI_Reduce(
        send_data, recv_data, 2, MPI_UNSIGNED_LONG, MPI_MIN, 0, MPI_COMM_WORLD);
    }

  }

  // finalise mpi
  MPI_Barrier(MPI_COMM_WORLD);
  MPI_Finalize();

  return EXIT_SUCCESS;
}
