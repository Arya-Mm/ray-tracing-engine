#include <iostream>

__global__ void hello(){
    printf("GPU is working\n");
}

int main(){
    hello<<<1,1>>>();
    cudaDeviceSynchronize();
    return 0;
}