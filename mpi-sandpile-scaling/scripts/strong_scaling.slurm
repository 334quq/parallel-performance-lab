#!/bin/bash
#SBATCH --job-name=sand_strong
#SBATCH --nodes=2               # Sufficient to cover P = 256 (2 * 128)
#SBATCH --ntasks-per-node=128
#SBATCH --time=01:00:00
#SBATCH --partition=standard
#SBATCH --qos=standard
#SBATCH --account=your-cluster-account
#SBATCH --output=strong_scaling-%j.out

module load PrgEnv-cray
module load craype-x86-rome
module load cray-mpich/8.1.27

cd "$SLURM_SUBMIT_DIR"

# recompile（cc -O3）
make clean
make

export OMP_NUM_THREADS=1

CSV=strong_scaling.csv
echo "P,Px,Py,steps,time_s,time_per_step_s" > "$CSV"

# Strong scaling: L is fixed at 512, offset = 256, P ranges from 1 to 256.
for P in 1 2 4 8 16 32 64 128 256; do
  echo "Running strong scaling case: P=$P"

  #Redirect all stdout and stderr to strong_P*.out to prevent avg_step from being lost when written to stderr.
  srun --ntasks=$P ./sandpile 256 > strong_P${P}.out 2>&1

  # Extract the last line "avg_step=..." from the output. Extract the last line "avg_step=..." from the output.
  line=$(grep "sandpile2d: steps=" strong_P${P}.out | tail -n 1)

  if [ -z "$line" ]; then
    echo "ERROR: no summary line found for P=$P, check strong_P${P}.out" >&2
    continue
  fi

  # Analyze the "avg_step" row：
  # For example：avg_step=2.189070e-04 s (L=512, steps=587085, Px=1, Py=1)
  read steps time tps <<< $(echo "$line" | \
    awk '{
           gsub(",", "");
           for (i=1;i<=NF;i++) {
             if ($i ~ /^steps=/)     { split($i,a,"="); s=a[2] }
             if ($i ~ /^time=/)      { split($i,a,"="); t=a[2] }
             if ($i ~ /^time\/step=/){ split($i,a,"="); tp=a[2] }
           }
           print s, t, tp
         }')

  # Px, Py
  case $P in
    1)   Px=1;  Py=1  ;;
    2)   Px=1;  Py=2  ;;
    4)   Px=2;  Py=2  ;;
    8)   Px=2;  Py=4  ;;
    16)  Px=4;  Py=4  ;;
    32)  Px=4;  Py=8  ;;
    64)  Px=8;  Py=8  ;;
    128) Px=8;  Py=16 ;;
    256) Px=16; Py=16 ;;
  esac

  echo "$P,$Px,$Py,$steps,$time,$tps" >> "$CSV"
done

echo "Strong scaling results written to $CSV"