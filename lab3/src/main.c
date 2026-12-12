#include <stdint.h> 
#include <stdio.h> 

volatile long dependent_result, scheduled_result;

__attribute__((noinline)) 
long dependent_kernel(const long *a) 
{ 
    long x = a[0]; // load 
    long y = x + 3; // immediate consumer: load-use RAW 
    long z = y * 6; // ALU RAW 
    return z + 5; // ALU RAW 
} 

__attribute__((noinline)) 
long scheduled_kernel(const long *a, const long *b) 
{ 
    long x = a[0]; // load A 
    long independent = b[0] + 7; // useful independent work 
    long y = x + 3; 
    return (y * 6) + independent; 
} 

int main(void) 
{ 
    long a[1] = {11}, b[1] = {13}; 
    dependent_result = dependent_kernel(a); 
    scheduled_result = scheduled_kernel(a,b); 
    // printf("dependent=%ld\n", dependent_result); 
    // printf("scheduled=%ld\n", scheduled_result); 
    return 0; 
} 
