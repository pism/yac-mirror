#! /bin/bash
#SBATCH --job-name=ICONtoy
#SBATCH --partition=mpi-compute
#SBATCH --output=ICONtoy-%j.out
#SBATCH --error=ICONtoy-%j.err
#SBATCH --nodes=4
#SBATCH --tasks-per-node=16
#SBATCH --time=10

source /sw/share/Modules/init/bash
module load openmpi_ib/1.6.2-static-intel12
ulimit -l unlimited

cd /scratch/mpi/mpioes/m300083/YAC/examples

echo start run at `date`
mpirun -n 32 ./ICON_toy_reg2d.x : -n 32 ./ICON_toy_unstruct.x
echo end run at `date`

