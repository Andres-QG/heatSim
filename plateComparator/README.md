# Plate Comparator


## Comparison of two plates

This program compares two binary files that store matrices. These matrices store temperatures represented in double precision floating numbers, so the program compares their dimensions and then compares the values stored in each cell.

The comparison between the pairs of cells of the matrices is done by the difference between both values against a sensitivity or epsilon value and not directly with equality comparators. This is because there may be arithmetic precision errors in the values of the matrices.

***

## Design

### Pseudo-code

[here](design/pseudo-code)

***

## User Manual

### Overview

The objective of the program is to compare two binary files to see if they store equivalent matrices.

## How to run?

**Compile**

```bash
make
```

### When it's compiled, then run the program

```bash
./bin/plateComparator [file_name_1] [file_name_2] [epsilon_value]
```

## Arguments

* **[file_name_1]** it contains the name, or path, of the first binary file to be compared. This argument is not optional.
* **[file_name_2]** it contains the name, or path, of the other binary file to be compared. This argument is not optional.
* **[epsilon_value]** is the sensitivity value to be used. This argument is not optional.

* Example:

  ```bash
  ./bin/proyecto02 ../jobs/job00x/plate001.bin ../jobs/job00x/plate001-2.bin 1.5
  ```

## Execution examples

* Example 0: Incorrect number of arguments

![UE0](design/img/UE0.png)

* Example 1: unable to opean a file

![UE1](design/img/UE1.png)

* Example 2: incorrect file format

![UE2](design/img/UE2.png)

* Example 3: matrices don't have the same dimensions

![UE3](design/img/UE3.png)

* Example 4: temperatures in both plates are different

![UE4](design/img/UE4.png)

* Example 5: temperatures in both plates are the same

![UE5](design/img/UE5.png)
  
***

## Authors

* Andres Quesada Gonzalez (C16105)
  * email: <andres.quesadagonzalez@ucr.ac.cr>

* Jose Luis Amador Mora (C10421)
  * email: <jose.amadormora@ucr.ac.cr>

* Juan Carlos Sequeira Jimenez (B68330)
  * email: <juan.sequeirajimenez@ucr.ac.cr>

* Juliana Maria Martinez Aguilar (C14468)
  * email: <juliana.martinezaguilar@ucr.ac.cr>
