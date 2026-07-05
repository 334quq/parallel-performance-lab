#!/bin/bash
#SBATCH --job-name=sand_weak
#SBATCH --nodes=2               
#SBATCH --ntasks-per-node=128    # full node; still fine for P<=64
#SBATCH --time=1-00:00:00
#SBATCH --partition=standard
#SBATCH --qos=standard
#SBATCH --account=your-cluster-account
#SBATCH --output=weak_scaling-%j.out


module load PrgEnv-cray
module load craype-x86-rome
module load cray-mpich/8.1.27

cd "$SLURM_SUBMIT_DIR"
export OMP_NUM_THREADS=1

# Back up the original sandpile.h (default L=512)
cp sandpile.h sandpile.h.bak

CSV=weak_scaling.csv
echo "P,L,Px,Py,steps,time_per_step_s" > "$CSV"

for LVAL in 256 512 1024 2048; do
  case $LVAL in
    256)  P=1;  Px=1; Py=1;;
    512)  P=4;  Px=2; Py=2;;
    1024) P=16; Px=4; Py=4;;
    2048) P=64; Px=8; Py=8;;
  esac

  echo "Setting L=$LVAL and running weak scaling case P=$P"

  # Modify the #define L line in sandpile.h
  sed -i "s/^#define L .*/#define L ${LVAL}/" sandpile.h

  make clean
  make

  # offset = L/2
  offset=$((LVAL / 2))

  srun --ntasks=$P ./sandpile $offset > weak_L${LVAL}_P${P}.out

  line=$(grep "sandpile2d: steps=" weak_L${LVAL}_P${P}.out | tail -n 1)
  read steps time tps <<< $(echo "$line" | \
    awk '{
           gsub(",",""); 
           for(i=1;i<=NF;i++){
             if($i ~ /^steps=/){split($i,a,"="); s=a[2]}
             if($i ~ /^time=/){split($i,a,"="); t=a[2]}
             if($i ~ /^time\/step=/){split($i,a,"="); tp=a[2]}
           }
           print s, t, tp
         }')

  # Weakly scaling tables are only required
  echo "$P,$LVAL,$Px,$Py,$steps,$tps" >> "$CSV"
done

# Restore the original sandpile.h (L=512), and make sure that the default L=512 is committed
mv sandpile.h.bak sandpile.h
make clean
make

echo "Weak scaling results written to $CSV"