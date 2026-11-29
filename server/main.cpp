#include "kernel.h"

#include <csignal>
#include <cstdlib>
#include <iostream>
#include <unistd.h>

namespace {
volatile std::sig_atomic_t g_stop = 0;

void HandleSignal(int)
{
    g_stop = 1;
}
}

int main()
{
    std::signal(SIGINT,HandleSignal);
    std::signal(SIGTERM,HandleSignal);

    Kernel* kernel = Kernel::GetKernel();
    if(!kernel->open()){
        std::cerr<<"server startup failed"<<std::endl;
        return EXIT_FAILURE;
    }
    std::cout<<"server is running"<<std::endl;

    while(!g_stop){
        pause();
    }

    kernel->close();
    return EXIT_SUCCESS;
}
