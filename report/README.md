# Concurrent OpenMP simulation

## Analysis on parallelizing the serial version

### Before implementing analysis

Once the serial version is working the team tested it's performance on little, medium and big sized tests, that way the performance can be measured into time taken by the program to do all he work on one process with one thread. The critical zones of this code were taken with Valgrind Cachegrind and Kcachegrind visualization as can be seen on this screenshot:

![KC-serial](resources/KCG-serial.png)

Cachegrind help us know where is the program taking more time from the parts we got control over on the code. Although as a whole these calls are not the most time consuming ones, they're the most significative to look at as they are showed on this code, this are parts which we got control over, so it can be noted that parallelizing this parts can be beneficial for the programs performance. As the screenshot shows the most time taking calls are the ones that take information about the jobs like 'writeReport' or 'run' that's the main function of the plate processing.

### Analysis prior to the implementation

The design the team picked up, takes an approach on the jobs, as a list of jobs with certain characteristics are processed over a certain plate matrix. Multiple threads can distribute the jobs, on this part we decided to distribute the Matrix initial values read from the .bin file and also the "run" subroutine as it makes the simulation over the plate matrix. This way instead of processing job by job it can process various at the same time.

For the mapping type, it seams that the best approach is to do a dynamic one, as most of the time it can be better than the static ones, because of their versatility in regard of the different variations a user can take when entering the simulation values.

It is also important to note that the "strategy" of conditionally safe thread work was taken into consideration since the design phase, as this approach makes the access direct and thread safe at the same time, on this program the data race condition is avoided as every thread is taking a different job that no other thread will access cause of the vector indexing.

## Serial vs OpenMP

This comparation was made with an example in which the difference can be noticeable but at the same time taking into consideration the time it'll take to process (specially on the serial version) as Cluster is not available and bigger cases take various hours processing.

With that taken into cosideration, this is the durations with a medium-small test and 8 threads on the openMP implementation

|version|serial|block|cyclic|block-cyclic|dynamic|guided|
|-|-|-|-|-|-|-|
|duration(secs)|287|154|65|128|61|69|
|speed-up|1|1.863|4.415|2.242|4.705|4.160|
|efficiency|1|0.233|0.552|0.280|0.588|0.521|

### Duration graph

![comparison1.1](resources/gd-svomp.svg)

### Efficiency/speed-up graph

![comparison1.2](resources/ges-svomp.svg)

### Performance analysis

With this test it is noticeable the impact of concurrency on the simulation, being that even on the worse mapping performance it almost cuts the duration of it by a half (compared with the serial version). This measurements also provided useful information for taking decisions about the mapping options looking towards the distribution and concurrency "mix" that'll happen on the next version.

There's also good news when taking efficiency into cosideration as it got big time improvements when at the same time improving the duration by a lot, more than 4 times faster to be exact.

In this scenario is also shown that the best option would be the dynamic mapping as mentioned earlier, and it's do to its capacity to take threads that worked on a earsier task to go instantly into another, avoiding imbalances on the workload of every thread, which is very useful in this case, as it takes various simulation inputs that some are much faster than others.

***

# Distributed and hybrid simulation OpenMPI + OpenMP

## Performance comparation

On this section three implementations will be taken into consideration:

* Concurrent with OpenMP
* Distributed with OpenMPI
* Hybrid (OpenMP+MPI)

And the next measurements will be made in order to compare the performance of the three when processing the same test case:

* Concurrent version will be measured with 8 threads.
* Distributed version with 24 processes with 1 thread each.
* Hybrid with 3 processes with 8 threads each.

Results are the following:

||Serial|Concurrent(dynamic-8 threads)|Distributed(24 processes - 1 thread)|Hybrid(3 processes-8 threads)
|-|-|-|-|-|
|duration(secs)|287|61|156|52|
|speed-up|1|4.705|1.840|5.520|
|efficiency|1|0.588|0.076|0.229|

### Duration graph

![comparison2.1](resources/gd-ompi.svg)

### Efficiency/speed-up graph

![comparison2.2](resources/ges-ompi.svg)

### Performance analysis

The results from this "experiment" are almost as expected, although the distributed performed poorly(at least from what we expected), both the concurrent and the hybrid versions performed very well, overpassing the serial version in terms of duration by almost 5 times on the concurrent and more than 5 on the hybrid.

As expected the distribution approach takes much less time but at the same time the efficiently is highly impacted as it uses many resources, even more noticeable if this simulation runs like originally planned (on a cluster).

The performance of the distributed experiment can be due to the nature of the problem to solve or even the implementation of the code, as the distribution of the processes workload is done by static block, which may not be as favorable in this case. However even with that poor efficiency and being the worst out of all on the efficiency/speed-up balance, it can stills manage to almost double the speed of processing of the serial version.

As a conclusion the experiment shows what's expected, an speed-up caused by the distribution MPI technology provides. It has been proved that this approaches can lead to better results when giving an optimization to a program.
