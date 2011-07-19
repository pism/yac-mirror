
~/OpenMPI-1.4.3_G95/bin/mpicc -g -c cham_init.c
~/OpenMPI-1.4.3_G95/bin/mpicc -g -c cham_cfinalize.c
~/OpenMPI-1.4.3_G95/bin/mpicc -g -c cham_send.c
~/OpenMPI-1.4.3_G95/bin/mpicc -g -c mpi_test1.c
~/OpenMPI-1.4.3_G95/bin/mpicc -g cham_init.o cham_cfinalize.o cham_send.o mpi_test1.o -o mpi_test1

