# Emergency-Allocation-Resource-System

An emergency resource allocation system written in C++. It reads supply depots, disasters and the
routes between them from CSV files, then allocates food, water, medical supplies and shelter using
two approaches: a greedy algorithm and a graph-based max flow algorithm (Edmonds-Karp). Both report
the shipments, the unmet demand and the running time, so the results can be compared.

## Project layout

```
Emergency-Allocation-Resource-System/
├── src/
│   ├── resource-main.cpp
│   ├── data.h
│   ├── greedy.h
│   └── graph.h
├── data/
│   └── test0/               sample data set
├── tests/                   each folder holds disasters, supplies and routes CSV files
│   ├── blank/
│   ├── conflict/
│   ├── dense/
│   ├── large/
│   ├── medium/
│   ├── normal/
│   └── scarcity/
├── docs/
│   ├── EECE7205_Team11_Final_Project_Report.pdf
│   ├── EECE7205_Final_Presentation.pptx
├── media/
│   └── EECE7205_Demo.mp4
└── README.md
```

## Build and run

The program finds its data using relative paths, so build and run it from the `src` folder:

```
cd src
g++ -std=c++17 -O2 resource-main.cpp -o resource
./resource
```

No data is loaded at startup. At the `>` prompt, load the sample data or a test case, then run both
allocations:

```
sample
compare
load ../tests/conflict
compare
quit
```

Type `help` to see all commands.
