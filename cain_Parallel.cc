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

    // Ensure M > num_samples
    if (M <= num_samples) {
        std::cerr << "Error: M must be greater than num_samples." << std::endl;
        MPI_Finalize();
        return 1;
    }

    // Calculate n
    int n = M / num_samples;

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

    // 1/10 of num_samples for progress tracking
    int progress_interval = (num_samples < 10) ? 1 : num_samples / 10;

    for (int i = 0; i < num_samples; ++i) {
        double laserwl = gaussian_wavelengths[i];

        // Generate a random positive odd integer for Rand
        int odd_num = generate_random_odd(generator);

        // Write the data to scatter.i file
        std::ofstream scatter_file("scatter" + std::to_string(world_rank) + ".i");
        scatter_file << "HEADER  'Back Scattering X-ray Source';\n"
                     << "ALLOCATE MP=200000000;\n"
                     << "SET  Rand=" << odd_num << ", photon=1, electron=2, positron=3, n=" << n << ",  ! Set n to M/num_samples\n"
                     << "  mm=1D-3, micron=1D-6, nm=1D-9, mu0=4*Pi*1D-7,\n"
                     << "  an=1.25D9, ee=47D6,  gamma=ee/Emass, beta=Sqrt(1-1/(gamma*gamma)), sigmaE=0.003, necut=5.0,\n"
                     << "  sigz=10D-12*Cvel, !electron pulse length\n"
                     << "  nzcut=5.0,\n"
                     << "  sigmax=30.000*micron, sigmay=30.000*micron, nxcut=5.0, nycut=5.0,\n"
                     << "  emitx=(1.5D-6)/(beta*gamma), emity=(1.5D-6)/(beta*gamma),\n"
                     << "  betax=sigmax*sigmax/emitx, betay=sigmay*sigmay/emity, alphax=0.0, alphay=0.0,\n"
                     << "  laserwl=" << laserwl << "*nm, pulseE=1.5,\n"
                     << "  sigmaxL=10.000*micron, sigmayL=10.000*micron, rlx=4*Pi*sigmaxL*sigmaxL/laserwl, rly=4*Pi*sigmayL*sigmayL/laserwl,\n"
                     << "  sigt=0.1D-12*Cvel, !laser pulse length\n"
                     << "  ntcut=5.0,\n"
                     << "  powerd=0.50908D22, lambar=laserwl/(2*Pi), omegal=Hbarc/lambar,\n"
                     << "  xisq=powerd*mu0*Cvel*(lambar/Emass)^2, xi=Sqrt(xisq),\n"
                     << "  eta=omegal*ee/Emass^2, lambda=4*eta,\n"
                     << "  angle=180*Deg,dex=00.000*micron,dey=00.000*micron,\n"
                     << "  delay=00.000D-12*Cvel, deviation=0*micron,\n"
                     << "  dx=00.000*micron,dy=00.000*micron, dcp=0;  ! dcp=CP-to-IP distance\n"
                     << "SET MsgLevel=1;\n"
                     << "! BEAM  FILE='1';\n"
                     << "BEAM  RIGHT, KIND=electron, NP=n, AN=an, E0=ee,\n"
                     << "  TXYS=(0,0,0,0),  GCUTT=ntcut,\n"
                     << "  BETA=(betax,betay), EMIT=(emitx,emity), SIGT=sigz, SIGE=sigmaE, SPIN=(0,0,0) ;\n"
                     << "LASER LEFT, WAVEL=laserwl, POWERD=powerd,\n"
                     << "     TXYS=(-dcp+delay,dx,dy,-dcp),\n"
                     << "     E3=(Sin(angle), 0, Cos(angle)), E1=(Cos(angle), 0, -Sin(angle)),\n"
                     << "     RAYLEIGH=(rlx,rly), SIGT=sigt, GCUTT = ntcut, STOKES=(0,0,1),\n"
                     << "     TDL=(1,1) ;\n"
                     << "LASERQED  COMPTON, NPH=0, XIMAX=1.1*xi, LAMBDAMAX=1.1*lambda, PMAX=1 ;\n"
                     << "SET MsgLevel=0;  FLAG OFF ECHO;\n"
                     << "SET  it=0;\n"
                     << "PRINT CPUTIME;\n"
                     << "PUSH  Time=(-(ntcut*sigt+nzcut*sigz)/2-dcp+delay/2,(ntcut*sigt+nzcut*sigz)/2-dcp+delay/2,500);\n"
                     << "     IF Mod(it,100)=0;\n"
                     << "       PRINT Time;\n"
                     << "     ENDIF;\n"
                     << "     SET it=it+1;\n"
                     << "ENDPUSH;\n"
                     << "DRIFT T = 1.0,KIND = photon;\n"
                     << "WRITE BEAM,FILE='X_ray" << world_rank << ".txt',RIGHT,KIND = photon;\n"
                     << "STOP;\n";

        scatter_file.close();

        // Run CAIN program and redirect output to a log file
        std::string command = "./cain.exe < scatter" + std::to_string(world_rank) + ".i > cain_output" + std::to_string(world_rank) + ".log 2>&1";
        system(command.c_str());

        // Append X_ray.txt contents (from the second line onward) to Total_X_ray_Gaussian.txt
        std::ofstream output_file("Total_X_ray_Gaussian_" + std::to_string(world_rank) + ".txt", std::ios::app);
        std::ifstream xray_file("X_ray" + std::to_string(world_rank) + ".txt");
        std::string line;
        bool first_line = true;
        while (std::getline(xray_file, line)) {
            if (!first_line) {
                output_file << line << std::endl;
            }
            first_line = false;
        }

        xray_file.close();
        output_file.close();

        // Print progress every 100 iterations
        if ((i + 1) % progress_interval == 0) {
            std::cout << "MPI process " << world_rank << " completed " << (i + 1) << " out of " << num_samples << " runs" << std::endl;
        }

    }

    // Calculate and print total runtime
    std::time_t end_time = std::time(nullptr);
    double runtime = std::difftime(end_time, start_time);
    std::cout << "MPI process " << world_rank << " total runtime: " << runtime << " seconds" << std::endl;

    std::cout << "CAIN simulations completed and results appended to Total_X_ray_Gaussian_" << world_rank << ".txt" << std::endl;

    // Finalize the MPI environment
    MPI_Finalize();
    
    return 0;
}
