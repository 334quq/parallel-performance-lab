.PHONY: help summary mpi openmp cache clean

help:
	@echo "Targets:"
	@echo "  make summary  - print benchmark summaries from included CSV files"
	@echo "  make mpi      - build MPI sandpile project"
	@echo "  make openmp   - build OpenMP scheduling project"
	@echo "  make cache    - run cache-layout benchmark"
	@echo "  make clean    - remove build products"

summary:
	python3 scripts/summarise_results.py

mpi:
	$(MAKE) -C mpi-sandpile-scaling

openmp:
	$(MAKE) -C openmp-dynamic-affinity-scheduler

cache:
	cd cache-aware-c-optimization && ./benchmark.sh

clean:
	-$(MAKE) -C mpi-sandpile-scaling clean
	-$(MAKE) -C openmp-dynamic-affinity-scheduler clean
	-rm -f cache-aware-c-optimization/baseline/baseline cache-aware-c-optimization/optimised/optimised
