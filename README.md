# CoreBalance

Benchmark fixed partitions against adaptive chunk reservations using atomic counters and C++20 joining threads. Each run compares every result with a serial reference. Five sizes include empty and uneven batches. Timings include thread creation and joining. Each policy discards one warm-up and reports ten measured runs. Repeat on idle hardware before inferring speedups. Linux build command is `g++ -O2 -std=c++20 -pthread main.cpp -o core && ./core`.

## Run locally

Use a Visual Studio Developer PowerShell with C++20 support. Run from the repository root.

```powershell
cl /std:c++20 /EHsc /O2 main.cpp
.\main.exe
```

The Windows workflow runs on pushes, pull requests and manual dispatch. Check the Actions log for results.
