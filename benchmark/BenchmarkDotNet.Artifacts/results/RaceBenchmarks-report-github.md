```

BenchmarkDotNet v0.14.0, Ubuntu 24.04.4 LTS (Noble Numbat)
AMD Ryzen 5 6600H with Radeon Graphics, 1 CPU, 12 logical and 6 physical cores
.NET SDK 8.0.134
  [Host]   : .NET 8.0.34 (8.0.3426.52217), X64 RyuJIT AVX2
  ShortRun : .NET 8.0.34 (8.0.3426.52217), X64 RyuJIT AVX2

Job=ShortRun  IterationCount=3  LaunchCount=1  
WarmupCount=3  

```
| Method    | Mean      | Error     | StdDev    | Ratio | RatioSD |
|---------- |----------:|----------:|----------:|------:|--------:|
| Mutex     |  2.369 ms | 0.0589 ms | 0.0032 ms |  1.00 |    0.00 |
| Semaphore |  5.607 ms | 0.5780 ms | 0.0317 ms |  2.37 |    0.01 |
| Barrier   | 10.765 ms | 2.5072 ms | 0.1374 ms |  4.54 |    0.05 |
| SpinLock  |  6.653 ms | 8.0907 ms | 0.4435 ms |  2.81 |    0.16 |
| SpinWait  |  4.375 ms | 4.1342 ms | 0.2266 ms |  1.85 |    0.08 |
| Monitor   |  3.898 ms | 1.0345 ms | 0.0567 ms |  1.65 |    0.02 |
