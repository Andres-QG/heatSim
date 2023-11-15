// Copyright [2023] <Andres Quesada, Juan C. Sequeira, Jose Amador, Juliana
// Martinez>

#ifndef HEATDATA_HPP
#define HEATDATA_HPP

#include <string>
#include <vector>

struct heatData {
  /**
   * @brief Name of the .bin file that contains the plate matrix
   *
   */
  std::string plateName;
  /**
   * @brief Time duration a state is set to last
   *
   */
  double stateTimePeriod = 0.0;
  /**
   * @brief Thermal diffusivity (α) of the plate in the simulation
   *
   * - About [thermal
   * diffusivity](https://en.wikipedia.org/wiki/Thermal_diffusivity)
   *
   */
  double thermalDiffusivity = 0.0;
  /**
   * @brief Dimensions(h) of a plate squared cell
   *
   */
  double cellDimensions = 0.0;
  /**
   * @brief Minimum significative heat change on the plate (ε).
   *
   */
  double equilibriumPointSensitivity = 0.0;
  /**
   * @brief Amount of state changes to get to the equilibrium point
   *
   */
  int64_t stateCount = 0;
  /**
   * @brief Matrix that contains the temperature of the plate on different
   * points represented by cells
   *
   */
  std::vector<std::vector<double>> plateMatrix;
};

#endif
