// Copyright [2023] <Andres Quesada, Juan C. Sequeira, Jose Amador, Juliana
// Martinez>

#include <mpi.h>
#include <omp.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "heatSimulation.hpp"

/**
 * @brief Determines the start of the thread job
 * @param rank range of the job
 * @param end where the job ends
 * @param workers number of threads
 * @param begin where the job starts
 */
int calculate_start(int rank, int end, int workers, int begin);

/**
 * @brief Determines the end point of the thread work
 * @param rank range of the job
 * @param end where the job ends
 * @param workers number of threads
 * @param begin where the job starts
 */
int calculate_finish(int rank, int end, int workers, int begin);

/**
 * @brief
 *
 * @see heatData
 * @return error code: EXIT-SUCCESS(0) if there's no errors during the process,
 * EXIT_FAILURE(1) otherwise.
 */
int mainProcessReceiveAllStateCounts(std::vector<heatData> &platesHeatData);

/**
 * @brief Get the arguments into the correspondent place
 *
 * @details It prints the usage if the user uses the arguments incorrectly
 *
 * @param argc arg count
 * @param argv arg vector
 * @param job Name of the file with the jobs
 * @param jobDirectory Folder where the job file is
 * @param outputDirectory Folder where the reports will be stored
 * @param threadCount Amount of threads each process will have
 * @return error code: EXIT-SUCCESS(0) if there's no errors during the process,
 * EXIT_FAILURE(1) otherwise.
 */
int analyzeArgs(int argc, char *argv[], std::string &job,
                std::string &jobDirectory, std::string &outputDirectory,
                uint64_t &threadCount) {
  threadCount = std::thread::hardware_concurrency();
  if (argc == 4) {
    job = argv[1];
    jobDirectory = argv[2];
    outputDirectory = argv[3];
  } else if (argc == 5) {
    job = argv[1];
    threadCount = std::stoul(argv[2]);
    jobDirectory = argv[3];
    outputDirectory = argv[4];
  } else {
    std::cout << "Usage: You need to put at least 3 arguments, which are the "
                 "following: job(the job file with it's extension, "
                 "jobDirectory(where  'job' is on your system) and "
                 "outputDirectory(where you want the reports from the "
                 "simulation to be), all on that order, if you want to specify "
                 "the thread count put it as the second argument)\n";
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

int startSimulation(int argc, char *argv[]) {
  std::string job, jobDirectory, outputDirectory;
  uint64_t threadCount;

  if (analyzeArgs(argc, argv, job, jobDirectory, outputDirectory,
                  threadCount) == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }

  if (MPI_Init(&argc, &argv) != MPI_SUCCESS) {
    std::cerr << "Error: Unable to init MPI processes" << std::endl;
    return EXIT_FAILURE;
  }
  std::vector<heatData> jobs;
  if (getPlatesHeatData(job, jobDirectory, jobs) == EXIT_FAILURE) {
    MPI_Finalize();
    return EXIT_FAILURE;
  }
  int begin = 0;
  int end = jobs.size();
  int process_count = -1;
  MPI_Comm_size(MPI_COMM_WORLD, &process_count);
  int process_number = -1; // rank
  MPI_Comm_rank(MPI_COMM_WORLD, &process_number);
  int start_index = calculate_start(process_number, end, process_count, begin);
  int finish_index =
      calculate_finish(process_number, end, process_count, begin);

  // Remove the folder part of plateName
  std::string folderPath = jobDirectory + "/";
#pragma omp parallel for schedule(dynamic)                                     \
    num_threads(threadCount) default(none)                                     \
        shared(jobs, start_index, finish_index, jobDirectory, outputDirectory, \
               std::cerr)
  for (int job_index = start_index; job_index < finish_index; ++job_index) {
    try {
      run(&jobs[job_index], jobDirectory, outputDirectory);
    } catch (const std::exception &e) {
      std::cerr << e.what() << std::endl;
    }
  }
  int error = EXIT_SUCCESS;
  if (process_number == 0) {
    if (mainProcessReceiveAllStateCounts(jobs) == EXIT_FAILURE) {
      error = EXIT_FAILURE;
    }
    writeReport(jobs, job, jobDirectory, outputDirectory);
  } else {
    // Send all jobs state count
    for (int job_index = start_index; job_index < finish_index; ++job_index) {
      if (MPI_Send(&jobs[job_index].stateCount, 1, MPI_INT64_T, 0, 0,
                   MPI_COMM_WORLD) != MPI_SUCCESS) {
        std::cerr << "Error: Unable to send state count" << std::endl;
        error = EXIT_FAILURE;
      }
    }
  }
  MPI_Barrier(MPI_COMM_WORLD);
  MPI_Finalize();
  return error;
}

int mainProcessReceiveAllStateCounts(std::vector<heatData> &platesHeatData) {
  int begin = 0, end = platesHeatData.size();
  int error = EXIT_SUCCESS;

  int process_count = -1;
  MPI_Comm_size(MPI_COMM_WORLD, &process_count);

  int start_index = -1, finish_index = -1;
  for (int source = 1; source < process_count; ++source) {
    start_index = calculate_start(source, end, process_count, begin);
    finish_index = calculate_finish(source, end, process_count, begin);
    for (int job_index = start_index; job_index < finish_index; ++job_index) {
      if (MPI_Recv(&platesHeatData[job_index].stateCount, 1, MPI_INT64_T,
                   source, 0, MPI_COMM_WORLD,
                   MPI_STATUS_IGNORE) != MPI_SUCCESS) {
        std::cerr << "Error: Unable to receive state count" << std::endl;
        error = EXIT_FAILURE;
      }
    }
  }
  return error;
}

int getPlatesHeatData(const std::string &jobFileName,
                      const std::string &jobPath,
                      std::vector<heatData> &platesHeatData) {
  std::string fileName = "";
  if (jobPath == "") {
    fileName = jobFileName;
  } else {
    fileName = jobPath + "/" + jobFileName;
  }
  std::ifstream jobFile(fileName);
  if (!jobFile) {
    std::cerr << "Error: Unable to open the file\n";
    return EXIT_FAILURE;
  }
  std::string plateLine;
  // Separate by lines
  while (std::getline(jobFile, plateLine)) {
    // Separate by spaces
    std::istringstream iss(plateLine);
    heatData data;
    // Store data
    iss >> data.plateName >> data.stateTimePeriod >> data.thermalDiffusivity >>
        data.cellDimensions >> data.equilibriumPointSensitivity;
    // Add folder to the path
    if (jobPath != "") {
      data.plateName = jobPath + "/" + data.plateName;
    }

    platesHeatData.push_back(data);
  }
  jobFile.close();
  return EXIT_SUCCESS;
}

void readPlateData(heatData &inputHeatData) {
  std::ifstream plateFile(inputHeatData.plateName, std::ifstream::binary);
  if (plateFile) {
    // get length of file
    plateFile.seekg(0, plateFile.end);
    uint64_t lengthFile = plateFile.tellg();
    plateFile.seekg(0, plateFile.beg);

    // verify that the file contains information in bytes
    // and at least the size of the matri
    if (lengthFile % 8 == 0 && lengthFile >= 16) {
      uint64_t rows;
      uint64_t columns;

      // get matrix size information
      plateFile.read(reinterpret_cast<char *>(&rows), sizeof(uint64_t));
      plateFile.read(reinterpret_cast<char *>(&columns), sizeof(uint64_t));

      // resize plateMatrix with rows and columns information
      inputHeatData.plateMatrix.resize(rows, std::vector<double>(columns));

      // verify that plateFile contains only the matrix information
      // (excluding sizes)
      if (rows * columns == (lengthFile - 16) / 8) {
        // store information in plateMatrix
        for (uint64_t i = 0; i < rows; i++) {
          for (uint64_t j = 0; j < columns; j++) {
            double actual;
            plateFile.read(reinterpret_cast<char *>(&actual), sizeof(double));
            inputHeatData.plateMatrix[i][j] = actual;
          }
        }
      }
    }
    // close plateFIle
    plateFile.close();
  }
}

void run(heatData *data, std::string jobPath,
         const std::string &outputDirectory) {
  // Get matrix
  readPlateData(*data);
  // Determine how many rows and columns the matrix has, to create the matrix of
  // the next state
  int rows = data->plateMatrix.size();
  int columns = data->plateMatrix[0].size();
  // Calculate a/h^2
  double factor =
      data->thermalDiffusivity / (data->cellDimensions * data->cellDimensions);
  int isHeatStabilized = 1;
  // Cycle running as long as heat is not stabilized
  while (isHeatStabilized != 0) {
    // Matrix to store the result of the next state
    std::vector<std::vector<double>> result(rows, std::vector<double>(columns));
    // Calculate the next state
    isHeatStabilized = nextState(data, &result, factor);
    // Updates the counter and time values
    data->stateCount++;
    //  Update the matrix value
    saveStage(data, result);
  }
  // Export final matrix result
  if (exportPlateMatrix(*data, jobPath, outputDirectory) == EXIT_FAILURE) {
    throw std::runtime_error("Unable to export matrix");
  }
}

int nextState(heatData *data, std::vector<std::vector<double>> *result,
              double factor) {
  int isHeatStabilized = 0;
  // Determine how many rows and columns the matrix has
  int rows = data->plateMatrix.size() - 1;
  int columns = data->plateMatrix[0].size() - 1;
  //  To access to the result pointer
  std::vector<std::vector<double>> &copyResult = *result;
  // Cycle for calculating each of the new cells
  for (int i = 1; i < rows; i++) {
    for (int j = 1; j < columns; j++) {
      // Calculates the sum of adjacent values
      double sum = data->plateMatrix[i - 1][j] + data->plateMatrix[i][j + 1] +
                   data->plateMatrix[i + 1][j] + data->plateMatrix[i][j - 1] -
                   (4 * data->plateMatrix[i][j]);
      // Calculate the new state of the cell
      double cellResult =
          data->plateMatrix[i][j] + data->stateTimePeriod * factor * sum;

      //  To evaluate if the heat has stabilized in the plate
      double subtract = cellResult - data->plateMatrix[i][j];
      if (std::abs(subtract) > data->equilibriumPointSensitivity) {
        isHeatStabilized++;
      }
      copyResult[i][j] = cellResult;
    }
  }
  return isHeatStabilized;
}

void saveStage(heatData *data, std::vector<std::vector<double>> result) {
  // Determine how many rows and columns the matrix has
  int rows = data->plateMatrix.size() - 1;
  int columns = data->plateMatrix[0].size() - 1;
  // Copies the cells of the matrix
  for (int i = 1; i < rows; i++) {
    for (int j = 1; j < columns; j++) {
      data->plateMatrix[i][j] = result[i][j];
    }
  }
}

int writeReport(std::vector<heatData> &platesHeatData, std::string &jobFileName,
                const std::string &jobPath,
                const std::string &outputDirectory) {
  std::string fileName = "";
  if (jobPath == "") {
    fileName = jobFileName;
  } else {
    fileName = jobPath + '/' + outputDirectory + '/' + jobFileName;
  }
  // Remove .txt
  size_t dotPos = fileName.find_last_of('.');
  if (dotPos == std::string::npos) {
    std::cerr << "Error: Unable to find the file extension\n";
    return EXIT_FAILURE;
  }
  std::string reportName = fileName.substr(0, dotPos);
  // filepath/job###.tsv
  reportName += ".tsv";

  std::ofstream reportFile(reportName);
  if (!reportFile) {
    std::cerr << "Error: Unable to Open File\n";
    return EXIT_FAILURE;
  }
  std::string folderPath = jobPath + "/";
  std::string plateDirectName;
  for (const auto &data : platesHeatData) {
    // Remove the folder part of plateName
    size_t pos = data.plateName.find(folderPath);
    if (pos != std::string::npos) {
      plateDirectName = data.plateName;
      plateDirectName.erase(pos, folderPath.length());
    } else {
      plateDirectName = data.plateName;
    }
    // Put the data into the report file
    reportFile << plateDirectName << '\t' << data.stateTimePeriod << '\t'
               << data.thermalDiffusivity << '\t' << data.cellDimensions << '\t'
               << data.equilibriumPointSensitivity << '\t' << data.stateCount
               << '\t' << format_time(data.stateTimePeriod * data.stateCount)
               << '\n';
  }
  reportFile.close();
  return EXIT_SUCCESS;
}

int exportPlateMatrix(heatData data, std::string jobPath,
                      const std::string &outputDirectory) {
  std::string folderPath = jobPath + "/";
  std::string plateDirectName;
  size_t pos = data.plateName.find(folderPath);
  if (pos != std::string::npos) {
    plateDirectName = data.plateName;
    plateDirectName.erase(pos, folderPath.length());
  } else {
    plateDirectName = data.plateName;
  }
  // Remove .bin extension from the plate name
  size_t dotPos = plateDirectName.find_last_of('.');
  // If There's no dot (no extension)
  if (dotPos == std::string::npos) {
    std::cerr << "Error: Unable to find the file extension\n";
    return EXIT_FAILURE;
  }
  // File extension removed
  std::string matrixReportName = jobPath + '/' + outputDirectory + '/' +
                                 plateDirectName.substr(0, dotPos) + "-" +
                                 std::to_string(data.stateCount) + ".tsv";
  // Output to the file
  std::ofstream matrixReportFile;
  matrixReportFile.open(matrixReportName,
                        std::ios::out | std::ios::binary | std::ios::trunc);
  if (!matrixReportFile) {
    std::cerr << "Error: Unable to Open File\n";
    return EXIT_FAILURE;
  }
  size_t rowCount = data.plateMatrix.size();
  size_t colCount = data.plateMatrix[0].size();
  // Write matrix size
  matrixReportFile << rowCount << '\t' << colCount << '\n';
  // Write  matrix values
  for (size_t row = 0; row < rowCount; ++row) {
    for (size_t col = 0; col < colCount; ++col) {
      matrixReportFile << data.plateMatrix[row][col] << '\t';
    }
    matrixReportFile << '\n';
  }
  matrixReportFile.close();
  return EXIT_SUCCESS;
}

void printMatriz(std::vector<std::vector<double>> matrix) {
  int rows = matrix.size();
  int columns = matrix[0].size();
  // Copies the cells of the matrix
  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < columns; j++) {
      printf("%.3f\t", matrix[i][j]);
    }
    printf("\n");
  }
}

int calculate_start(int rank, int end, int workers, int begin) {
  const int range = end - begin;
  return begin + rank * (range / workers) + std::min(rank, range % workers);
}

int calculate_finish(int rank, int end, int workers, int begin) {
  return calculate_start(rank + 1, end, workers, begin);
}
