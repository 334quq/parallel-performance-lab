#include <stdio.h>
#include <math.h>


#define N 2187
#define reps 1000 
#include <omp.h> 

double xx[N][N], yy[N][N], zz;
int len[N];  


void init1(void);
void init2(void);
void runloop(int);
void loop1chunk(int, int);
void loop2chunk(int, int);
void valid1(void);
void valid2(void);


int main(int argc, char *argv[]) { 

  double start1,start2,end1,end2;

  init1(); 

  start1 = omp_get_wtime(); 

  for (int r=0; r<reps; r++){ 
    runloop(1); 
  } 

  end1  = omp_get_wtime();  

  valid1(); 

  printf("Total time for %d reps of loop 1 = %f\n",reps, (float)(end1-start1)); 


  init2(); 

  start2 = omp_get_wtime(); 

  for (int r=0; r<reps; r++){ 
    runloop(2);
  } 

  end2  = omp_get_wtime(); 

  valid2(); 

  printf("Total time for %d reps of loop 2 = %f\n",reps, (float)(end2-start2)); 
} 

void init1(void){

  for (int i=0; i<N; i++){ 
    for (int j=0; j<N; j++){ 
      xx[i][j] = 0.0; 
      yy[i][j] = 1.618*(i+j); 
    }
  }

}

void init2(void){ 
  int i,j, expr; 

  for (int i=0; i<N; i++){ 
    expr =  i%( 4*(i/70) + 1); 
    if ( expr == 0) { 
      len[i] = N/3;
    }
    else {
      len[i] = 3; 
    }
  }

  for (int i=0; i<N; i++){ 
    for (int j=0; j<N; j++){ 
      yy[i][j] = (double) (i*j+1) / (double) (N*N); 
    }
  }

  zz = 0.0;
 
} 

void runloop(int loopid)  {

#pragma omp parallel default(none) shared(loopid) 
  {
    int myid  = omp_get_thread_num();
    int nthreads = omp_get_num_threads();
    int ipt = (int) ceil((double)N/(double)nthreads);
    int lo = myid*ipt;
    int hi = (myid+1)*ipt;
    if (hi > N) hi = N;

    switch (loopid) {
       case 1: loop1chunk(lo,hi); break;
       case 2: loop2chunk(lo,hi); break;
    }
  }
}

void loop1chunk(int lo, int hi) {
  int i,j;

  for (i=lo; i<hi; i++){
    for (int j=0; j<i; j++){
      xx[i][j] += log(yy[i][j]) / (double) N;
    } 
  }

}

void loop2chunk(int lo, int hi) {
  int i,j,k;

  double rNN = 1.0 / (double) (N*N);  
  double zztemp = 0.0; 

  for (i=lo; i<hi; i++){
    for (int j=0; j < len[i]; j++){
      for (int k=0; k<j; k++){ 
	zztemp += (k+1) * yy[i][j]* yy[i][j] * rNN;
      } 
    }
  }
#pragma omp atomic
  zz += zztemp; 

}

void valid1(void) { 
  
  double sumxx= 0.0; 
  for (int i=0; i<N; i++){ 
    for (int j=0; j<N; j++){ 
      sumxx += xx[i][j];
    }
  }
  printf("Loop 1 check: Sum of xx is %lf\n", sumxx);

} 


void valid2(void) { 
  
  printf("Loop 2 check: zz is %lf\n", zz);

} 
 

