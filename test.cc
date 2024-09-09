#include <mpi.h>
#include <iostream>
#include <cstdlib>  // for system()

int main(int argc, char *argv[]) {
    // Initialize the MPI environment
    MPI_Init(&argc, &argv);

    // Get the number of processes and the rank of the current process
    int world_size;
    MPI_Comm_size(MPI_COMM_WORLD, &world_size);
    
    int world_rank;
    MPI_Comm_rank(MPI_COMM_WORLD, &world_rank);

    // Each process runs the non-parallel program independently, passing different input files or parameters
    std::string command = "./fakeCain " + std::to_string(world_rank);
    
    std::cout << "MPI process " << world_rank << " is running command: " << command << std::endl;
    
    // Use system() to execute the external program
    int result = system(command.c_str());

    if (result == -1) {
        std::cerr << "MPI process " << world_rank << " encountered an error while running the program" << std::endl;
    }

    // Finalize the MPI environment
    MPI_Finalize();
    
    return 0;
}
