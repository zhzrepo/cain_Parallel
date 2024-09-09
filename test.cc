#include <mpi.h>
#include <iostream>
#include <cstdlib>  // for system()
#include <cmath>
#include <fstream>
#include <vector>
#include <string>
#include <ctime>
#include <random>  // For Gaussian distribution

// Function to generate a random positive odd integer that is not 1
int generate_random_odd(std::mt19937 &generator) {
    std::uniform_int_distribution<int> distribution(3, RAND_MAX);  // Ensure we start from 3 (odd numbers > 1)
    
    int rand_num;
    do {
        rand_num = distribution(generator);
    } while (rand_num % 2 == 0);  // Ensure the number is odd
    return rand_num;
}

// Function to generate Gaussian random numbers using C++ standard library
double generate_gaussian(std::mt19937 &generator, double mean, double stddev) {
    std::normal_distribution<double> distribution(mean, stddev);
    return distribution(generator);
}


int main(int argc, char *argv[]) {
    // Initialize the MPI environment
    MPI_Init(&argc, &argv);

    // Get the number of processes and the rank of the current process
    int world_size;
    MPI_Comm_size(MPI_COMM_WORLD, &world_size);
    
    int world_rank;
    MPI_Comm_rank(MPI_COMM_WORLD, &world_rank);

    // Start timer
    std::time_t start_time = std::time(nullptr);

    // Get the number of samples from command-line arguments
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <num_samples> <M>" << std::endl;
        MPI_Finalize();
        return 1;
    }

    int num_samples = std::atoi(argv[1]);
    int M = std::atoi(argv[2]);

    // Calculate n
    double n = static_cast<double>(M) / num_samples;

    // Parameters for Gaussian distribution
    double mean = 800.0;  // Mean (800 nm)
    double stddev = mean * 0.02;  // Standard deviation (2% of mean)

    // Create a random number generator and seed it
    std::random_device rd;
    std::mt19937 generator(rd());

    // Generate Gaussian distribution data
    std::vector<double> gaussian_wavelengths(num_samples);
    for (int i = 0; i < num_samples; ++i) {
        gaussian_wavelengths[i] = generate_gaussian(generator, mean, stddev);
    }

    for (int i = 0; i < num_samples; ++i) {
        std::cout << gaussian_wavelengths[i] << std::endl;
    }

    // 1/10 of num_samples for progress tracking
    int progress_interval = num_samples / 10;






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
