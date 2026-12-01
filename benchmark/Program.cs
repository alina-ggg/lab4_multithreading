using System.Diagnostics;
using BenchmarkDotNet.Running;

// класс для запуска двух способов измерения времени
public static class Program
{
    // выполняет пять замеров Stopwatch для каждого примитива
    private static void MeasureStopwatch(int threads, int length)
    {
        byte[] symbols = NativeRace.CreateSymbols(threads, length);
        Console.WriteLine("Stopwatch: время полной гонки в миллисекундах");
        Console.WriteLine("{0,-12} {1,12} {2,12}", "Примитив", "Среднее, мс", "Минимум, мс");
        for (int method = 0; method < NativeRace.Names.Length; ++method)
        {
            // проверяем данные и прогреваем алгоритм перед измерениями
            NativeRace.Execute(method, threads, length, symbols, true);
            double sum = 0;
            double minimum = double.MaxValue;
            for (int i = 0; i < 5; ++i)
            {
                Stopwatch timer = Stopwatch.StartNew();
                NativeRace.Execute(method, threads, length, symbols);
                timer.Stop();
                double elapsed = timer.Elapsed.TotalMilliseconds;
                sum += elapsed;
                minimum = Math.Min(minimum, elapsed);
            }
            Console.WriteLine("{0,-12} {1,12:F3} {2,12:F3}",
                              NativeRace.Names[method], sum / 5, minimum);
        }
    }

    // выбирает инструмент измерения по аргументу командной строки
    public static int Main(string[] args)
    {
        try
        {
            int threads = NativeRace.ReadSetting("LR4_THREADS", 4, 32);
            int length = NativeRace.ReadSetting("LR4_SYMBOLS", 1000, 10000);
            Console.WriteLine($"Потоков: {threads}, символов на поток: {length}");
            if (args.Length != 1)
                throw new ArgumentException("Укажите stopwatch или benchmark");
            if (args[0] == "stopwatch")
                MeasureStopwatch(threads, length);
            else if (args[0] == "benchmark")
            {
                var summary = BenchmarkRunner.Run<RaceBenchmarks>();
                if (summary.HasCriticalValidationErrors || summary.Reports.Any(report => !report.Success))
                    return 1;
            }
            else
                throw new ArgumentException("Неизвестный режим измерений");
            return 0;
        }
        catch (Exception error)
        {
            Console.Error.WriteLine(error.Message);
            return 1;
        }
    }
}
