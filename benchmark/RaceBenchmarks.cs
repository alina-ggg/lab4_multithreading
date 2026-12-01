using BenchmarkDotNet.Attributes;

// класс с шестью измерениями для BenchmarkDotNet
[ShortRunJob]
public class RaceBenchmarks
{
    private int threads;
    private int length;
    private byte[] symbols = Array.Empty<byte>();

    // подготавливает исходные данные до начала замеров
    [GlobalSetup]
    public void Setup()
    {
        threads = NativeRace.ReadSetting("LR4_THREADS", 4, 32);
        length = NativeRace.ReadSetting("LR4_SYMBOLS", 1000, 10000);
        symbols = NativeRace.CreateSymbols(threads, length);
        // проверяем корректность реализации до измерений
        for (int method = 0; method < NativeRace.Names.Length; ++method)
            NativeRace.Execute(method, threads, length, symbols, true);
    }

    // измеряет гонку с мьютексом
    [Benchmark(Baseline = true)]
    public int Mutex() => NativeRace.Execute(0, threads, length, symbols);

    // измеряет гонку с семафором
    [Benchmark]
    public int Semaphore() => NativeRace.Execute(1, threads, length, symbols);

    // измеряет гонку с барьером
    [Benchmark]
    public int Barrier() => NativeRace.Execute(2, threads, length, symbols);

    // измеряет гонку с активным ожиданием
    [Benchmark]
    public int SpinLock() => NativeRace.Execute(3, threads, length, symbols);

    // измеряет гонку с передачей управления при ожидании
    [Benchmark]
    public int SpinWait() => NativeRace.Execute(4, threads, length, symbols);

    // измеряет гонку с монитором
    [Benchmark]
    public int Monitor() => NativeRace.Execute(5, threads, length, symbols);
}
