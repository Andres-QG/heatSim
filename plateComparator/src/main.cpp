// Copyright [2023] <Andres Quesada, Juan C. Sequeira, Jose Amador, Juliana
// Martinez>

#include <math.h>
#include <string.h>

#include <fstream>
#include <iostream>

/**
 * @brief Compares two plate files
 * @param argc Argument count
 * @param argv Argument vector
 * @return EXIT_FAILURE in case of a incorrect number of arguments
 *  EXIT_SUCCESS other cases
 */
int main(int argc, char* argv[]) {
  if (argc == 4) {
    std::ifstream binaryFile1(argv[1], std::ifstream::binary);
    std::ifstream binaryFile2(argv[2], std::ifstream::binary);
    size_t epsilon = 3;
    if (binaryFile1 && binaryFile2) {
      // get length of file1
      binaryFile1.seekg(0, binaryFile1.end);
      uint64_t lengthFile1 = binaryFile1.tellg();
      binaryFile1.seekg(0, binaryFile1.beg);
      // get length of file2
      binaryFile2.seekg(0, binaryFile2.end);
      uint64_t lengthFile2 = binaryFile2.tellg();
      binaryFile2.seekg(0, binaryFile2.beg);
      // check files length
      if (lengthFile1 % 8 == 0 && lengthFile1 > 16 && lengthFile2 % 8 == 0 &&
        lengthFile2 > 16) {
          uint64_t dimensions[2][2] = {{0, 0} , {0, 0}};
        // dimensions of file1
        binaryFile1.read(reinterpret_cast<char*>(&dimensions[0][0]),
          sizeof(uint64_t));
        binaryFile1.read(reinterpret_cast<char*>(&dimensions[0][1]),
          sizeof(uint64_t));
        // dimensions of file2
        binaryFile2.read(reinterpret_cast<char*>(&dimensions[1][0]),
          sizeof(uint64_t));
        binaryFile2.read(reinterpret_cast<char*>(&dimensions[1][1]),
          sizeof(uint64_t));
        // check if file1 and file2 has the same dimensions
        if (dimensions[0][0] == dimensions[1][0] && dimensions[0][1] ==
          dimensions[1][1] &&
          dimensions[0][0] * dimensions[0][1] == (lengthFile1 - 16) / 8) {
          //
          bool areEqual = true;
          for (uint64_t i = 0; i < dimensions[0][0] && areEqual == true; ++i) {
            uint64_t aux[2] = {0, 0};
            for (uint64_t j = 0; j < dimensions[0][1] && areEqual == true;
              ++j) {
                binaryFile1.read(reinterpret_cast<char*>(&aux[0]),
                  sizeof(double));
                binaryFile2.read(reinterpret_cast<char*>(&aux[1]),
                  sizeof(double));
                // Check if the absolute value of the subtraction of the sums
                // is greater than epsilon
                if (fabs(aux[0] - aux[1]) > epsilon) {
                    std::cout << "The temperatures in both " \
                      "plates are different.\n";
                    areEqual = false;
                    break;
                }
            }
          }
          if (areEqual == true) {
            std::cout << "The temperatures in both plates are the same.\n";
          }
        } else {
          std::cout << "Matrices don't have the same dimensions\n";
        }
      } else {
        std::cerr << "Error: Incorrect file format\n";
      }
    } else {
      std::cerr << "Error: Unable to open a file\n";
    }
    if (binaryFile1) {
        binaryFile1.close();
    }
    if (binaryFile2) {
        binaryFile2.close();
    }
  } else {
    std::cerr << "Error: Incorrect number of arguments\n";
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
