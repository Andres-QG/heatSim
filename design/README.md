# Heat Simulation design

## Data structure(s) diagram(s)

### struct heatData

![heatDataDiagram](heatDataStrD.svg)

This struct contains the information that a job###.txt holds, this is information needed for the simulation.

* plateName: Is the name of the plate###.bin that holds information of the initial state of a plate Matrix.
* stateTimePeriod: How much does a stage is(inm terms of time(secs))
* thermalDiffusivity: α of a plate. [see](https://en.wikipedia.org/wiki/Thermal_diffusivity)
* cellDimensions: Dimensions of a cell on the plate matrix.
* equilibriumPointSensitivity: The point that guides the simulation into a last state (like a stop condition).
* stateCount: The amount of states needed to get to the last one.
* plateMatrix: A matrix with double precision floats that represent temperature on a plate.

With this information the simulation reaches the expected values and results for certain cases.

***

## Serial Implementation

This is the base implementation of the Heat simulation program, as it works on one thread and process (serially). This implementation can be divided into 3 tasks: 
1. Reading data from "input" files: This task consists on first reading all data from a job###.txt file and store each line of the job file as a "job" that will be stored into one struct heatData variable that's in a vector of struct heatData. Once the "basic" information of a 'job' is stored then it needs to get the intitial state of the plate matrix, this values will be extracted from a plate###.bin file that was specified when reading the job###.txt file.
2. Run the simulation over all the jobs: Each 'plate' will be processed until it's on the equilibrium point.
3. Export simulation results: Once all jobs were processed, then the data will be exported to a report file called the same as the job### file but on a tsv file. The matrixes last state is also reported on their own binary files. All of this is stored on the previously specified output directory (by args).

## Concurrent Implementation

The serial version is modified to take a concurrent approach, on this case what will be paralelized are the plate processing distribution, which means that everything to do with files is kept as serial, but the simulation "running" is paralelized with a certain amount of threads that are specified on the arguments when running the program (although if not specified the CPU count will be the thread count). This approach makes that various threads run the simulation on a certain plate at the same time, and as this plates will be taken from a vector by indexing it is not necessary to protect the access to the information with thread synchronization mechanisms, as it uses the conditionally safe approach.

## Hybrid(Concurrency+Distribution) Implementation

The concurrent version is modified to "mix" the concurrent approach with the distribution of multiple processes making a hybrid version with process and thread distribution. The process dsitribution is done by static block mapping, this way every process got multiple jobs to divide in between its threads, making the workload lighter regarding the serial version, as every process takes a "block" of jobs and then distributes it in between it threads.

The way it works is that all processes got all the jobs heatData, but using it's process_number they got their own working range, so every process can access just the jobs on that range ([start, finish[), processes run the simulation only on that range of jobs, once a plate reaches equilibrium then it exports the matrix report, and once all the process jobs are done then if the process number is greater than 0 it sends the stateCount to the process0(main process) so it can write the report (job###.tsv). Accordingly the process0(main process) runs all its jobs and then receives all of the other processes stateCount to write the report. This way all of the processes distribute all the simulations work except for the reading of the job file and the writing of the job report. Also note that the concurrent thread distribution remains the same as on the concurrent implementation. 


