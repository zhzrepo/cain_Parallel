# Minimum CMake version required
cmake_minimum_required(VERSION 3.10)

# Project name and version
project(MPI_Gaussian_CAINSIM VERSION 1.0)

# Enable MPI
find_package(MPI REQUIRED)

# Set the C++ standard to C++11 or newer (change if needed)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Include MPI directories
include_directories(${MPI_INCLUDE_PATH})

# Add the executable
add_executable(InputProgramName cain_Parallel.cc)  # Change 'cain_Parallel.cc' to your actual source file name

# Link the MPI libraries
target_link_libraries(InputProgramName ${MPI_CXX_LIBRARIES})

# Scripts or external files to be copied to the build directory
set(cain_Parallel_SCRIPTS
    cain.exe  # Add any other external scripts or files that need to be copied
)

# Copy the external scripts or executables to the build directory
foreach(_script ${cain_Parallel_SCRIPTS})
  configure_file(
    ${PROJECT_SOURCE_DIR}/${_script}
    ${PROJECT_BINARY_DIR}/${_script}
    COPYONLY
  )
endforeach()

