#!/bin/bash
#SBATCH --job-name=openmp_affinity
#SBATCH --account=your-cluster-account
#SBATCH --partition=standard
#SBATCH --qos=standard
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=32
#SBATCH --time=00:45:00
#SBATCH --hint=nomultithread

module load PrgEnv-cray
make loops2 loops2_simple loops2_advanced

export OMP_PROC_BIND=close
export OMP_PLACES=cores

THREADS="1 2 4 6 8 12 16 24 32"

echo "SLURM_CPUS_PER_TASK = $SLURM_CPUS_PER_TASK"

echo "threads,loop1_time,loop2_time" > static_times.csv
echo "threads,loop1_time,loop2_time" > simple_times.csv
echo "threads,loop1_time,loop2_time" > advanced_times.csv

for t in $THREADS; do
  export OMP_NUM_THREADS=$t

  # ----- static baseline -----
  echo "==== loops2_static, threads=$t ===="
  out_static=$(srun -n 1 -c $t --hint=nomultithread ./loops2)
  echo "$out_static"
  s1=$(echo "$out_static" | awk '/Total time for 1000 reps of loop 1/{print $NF}')
  s2=$(echo "$out_static" | awk '/Total time for 1000 reps of loop 2/{print $NF}')
  echo "$t,$s1,$s2" >> static_times.csv

  # ----- simple -----
  echo "==== loops2_simple, threads=$t ===="
  out_simple=$(srun -n 1 -c $t --hint=nomultithread ./loops2_simple)
  echo "$out_simple"
  s1=$(echo "$out_simple" | awk '/Total time for 1000 reps of loop 1/{print $NF}')
  s2=$(echo "$out_simple" | awk '/Total time for 1000 reps of loop 2/{print $NF}')
  echo "$t,$s1,$s2" >> simple_times.csv

  # ----- advanced -----
  echo "==== loops2_advanced, threads=$t ===="
  out_adv=$(srun -n 1 -c $t --hint=nomultithread ./loops2_advanced)
  echo "$out_adv"
  a1=$(echo "$out_adv" | awk '/Total time for 1000 reps of loop 1/{print $NF}')
  a2=$(echo "$out_adv" | awk '/Total time for 1000 reps of loop 2/{print $NF}')
  echo "$t,$a1,$a2" >> advanced_times.csv
done