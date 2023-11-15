// Copyright [2023] <Andres Quesada, Juan C. Sequeira, Jose Amador, Juliana
// Martinez>

#ifndef HEATSIMULATION_HPP
#define HEATSIMULATION_HPP

#include <cstdio>
#include <cstring>
#include <ctime>
#include <iostream>
#include <string>
#include <thread>
#include <vector>
//  #include <omp.h>  // version omp

#include "heatData.hpp"

/**
 * @brief Formats the time taken by the heat simulation on a certain plate
 *
 * @author Jeisson Hidalgo Cespedes
 *
 * @param seconds Time in seconds the simulation required
 * @return The time in seconds formatted like this: YYYY/MM/DD hh:mm:ss
 */
static std::string format_time(const time_t seconds) {
  // TODO(any): Using C until C++20 std::format() is implemented by compilers
  char text[48]; // YYYY/MM/DD hh:mm:ss
  const std::tm &gmt = *std::gmtime(&seconds);
  snprintf(text, sizeof text, "%04d/%02d/%02d\t%02d:%02d:%02d",
           gmt.tm_year - 70, gmt.tm_mon, gmt.tm_mday - 1, gmt.tm_hour,
           gmt.tm_min, gmt.tm_sec);
  return text;
}

/**
 * @brief It makes the simulation for various process with multiple threads.
 *
 * @param argc arg count
 * @param argv arg vector
 * @return error code: EXIT-SUCCESS(0) if there's no errors during the
 * process, EXIT_FAILURE(1) otherwise.
 */
int startSimulation(int argc, char *argv[]);

/**
 * @brief Reads the information about the simulation from the job###.txt file
 *
 * @param jobFileName job###.txt
 * @param jobPath Folder that contains the  job###.txt file
 * @param platesHeatData vector that will store data inputted by the job file
 * @return error code: EXIT-SUCCESS(0) if there's no errors during the process,
 * EXIT_FAILURE(1) otherwise.
 */
int getPlatesHeatData(const std::string &jobFileName,
                      const std::string &jobPath,
                      std::vector<heatData> &platesHeatData);

/**
 * @brief Reads the matrix information from the heatData plate
 * @param inputHeatData heatData with the plate information and the matrix
 * that plate represents
 */
void readPlateData(heatData &inputHeatData);

/**
 * @brief Method that calculates the state in which equilibrium is reached
 * @details which occurs when the heat has stabilized in the plate
 * @param data pointer to the struct containing the simulation information
 * @param jobPath Folder that stores the jobs file
 * @param outputDirectory Where the matrixes report will be
 */
void run(heatData *data, std::string jobPath,
         const std::string &outputDirectory);

/**
 * @brief Calculate the following state by applying the heat transfer formula
 * to the plate
 * @param data pointer to the struct containing the simulation information
 * @param result Pointer to store the new state information
 * @param factor The constant value of a/h^2
 * @return number of cells whose difference is greater than
 * equilibriumPointSensitivity
 */
int nextState(heatData *data, std::vector<std::vector<double>> *result,
              double factor);

/**
 * @brief Saves the information of the new plate state in the struct
 * @param data pointer to the struct containing the simulation information
 * @param result next state matrix
 */
void saveStage(heatData *data, std::vector<std::vector<double>> result);

/**
 * @brief writes the data inputted by the job file along with the state count
 * and the time taken by the simulations on a .tsv file
 *
 * @param platesHeatData vector that will store data inputted by the job file
 * @param jobFileName job###.txt
 * @param jobPath Folder that contains the job file
 * @param outputDirectory Where the matrixes report will be
 * @return error code: EXIT-SUCCESS(0) if there's no errors during the process,
 * EXIT_FAILURE(1) otherwise.
 */
int writeReport(std::vector<heatData> &platesHeatData, std::string &jobFileName,
                const std::string &jobPath, const std::string &outputDirectory);

/**
 * @brief
 *
 * @param jobPath Folder which contains the jobs file
 * @param outputDirectory Folder where the matrix will be exported.
 *
 * @see heatData
 * @return error code: EXIT-SUCCESS(0) if there's no errors during the
 * process, EXIT_FAILURE(1) otherwise.
 */
int exportPlateMatrix(heatData data, std::string jobPath,
                      const std::string &outputDirectory);

#endif
