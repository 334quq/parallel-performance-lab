#!/bin/bash
#SBATCH --job-name=sand_check
#SBATCH --nodes=1
#SBATCH --ntasks=16
#SBATCH --time=02:00:00
#SBATCH --partition=standard
#SBATCH --qos=standard
#SBATCH --account=your-cluster-account
#SBATCH --output=check_baseline-%j.out

module load PrgEnv-cray
module load craype-x86-rome
module load cray-mpich/8.1.27

cd "$SLURM_SUBMIT_DIR"

# 1. Compile "serial newbcs" (this can be done in the serial-reference subdirectory)
cd serial-reference
cc -O3 -Wall -o sandpile-newbcs sandpile-newbcs.c sandio.c
./sandpile-newbcs 256 > serial_L512.log
mv sand.ppm ../sand-serial-L512.ppm
cd ..

# 2. Compile 2D program (using the same make command as for strong_scaling)
make clean
make    # generate ./sandpile or ./sandpile2d

# 3. P=1: 2D MPI vs serial Image comparison
srun --ntasks=1 ./sandpile 256 > mpi2d_P1_L512.log
cp sand.ppm sand-2d-P1-L512.ppm

# 4. other P（Used solely to verify the consistency across P）
for P in 4 16; do
  srun --ntasks=$P ./sandpile 256 > mpi2d_P${P}_L512.log
  cp sand.ppm sand-2d-P${P}-L512.ppm
done

# 5. SHA256 Check if the pictures are completely identical
sha256sum sand-serial-L512.ppm sand-2d-P1-L512.ppm \
          sand-2d-P4-L512.ppm   sand-2d-P16-L512.ppm \
          > sha256_images.txt

# 6. CHANGES row
# 6.1 CHANGES row（Are all the P values within the 2D program consistent?）
for P in 1 4 16; do
  grep '^CHANGES step=' mpi2d_P${P}_L512.log > changes_P${P}.txt
done

# 6.2 Extract the "CHANGES" lines from the serial log.
grep '^CHANGES step=' serial-reference/serial_L512.log > changes_serial.txt

# serial vs P=1；P=1 vs P=4 / P=16
diff changes_serial.txt changes_P1.txt > diff_serial_P1.txt || true
diff changes_P1.txt     changes_P4.txt > diff_P1_P4.txt    || true
diff changes_P1.txt     changes_P16.txt> diff_P1_P16.txt   || true

echo "Baseline checks done."