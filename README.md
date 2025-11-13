# CPU Scheduling Algorithm Simulation

A discrete event simulation for comparing classic CPU scheduling algorithms. 
The simulation supports the following algorithms:
- First Come First Serve (FCFS)
- Round Robin
- Shortest Process Next (SPN)
- Multilevel Feedback Queue.


## How to Run
```bash
g++ main.cpp -o main
./main
```

## Description
The program is used to simulate four classic CPU scheduling algorithms and provide data for a comparative analysis of their performances. The simulation generates random CPU processes with configurable job and CPU parameters. The simulator tracks CPU idle and active time, as well as response time, turnaround time, wait time, and completion time for each process. The simulation is intended to model a multi-core commerical laptop.