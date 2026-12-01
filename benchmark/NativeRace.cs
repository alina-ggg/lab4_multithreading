using System.Runtime.InteropServices;

// класс для вызова алгоритмов C++ из модуля измерений
public static class NativeRace
{
    public static readonly string[] Names =
        { "Mutex", "Semaphore", "Barrier", "SpinLock", "SpinWait", "Monitor" };

    // подключает функцию гонки из общей библиотеки C++
    [DllImport("lr4race", EntryPoint = "run_native_race", CallingConvention = CallingConvention.Cdecl)]
    private static extern int Run(int method, int threads, int length,
                                  [In] byte[] symbols, int verify);

    // читает параметры эксперимента из переменных окружения
    public static int ReadSetting(string name, int defaultValue, int max)
    {
        string? value = Environment.GetEnvironmentVariable(name);
        if (value == null) return defaultValue;
        if (!int.TryParse(value, out int result) || result < 1 || result > max)
            throw new ArgumentException($"Некорректный параметр {name}");
        return result;
    }

    // формирует одинаковый набор случайных символов для обоих инструментов
    public static byte[] CreateSymbols(int threads, int length)
    {
        byte[] symbols = new byte[threads * length];
        Random random = new Random(7);
        for (int i = 0; i < symbols.Length; ++i)
            symbols[i] = (byte)random.Next(32, 127);
        return symbols;
    }

    // запускает гонку и проверяет код возврата библиотеки
    public static int Execute(int method, int threads, int length,
                              byte[] symbols, bool verify = false)
    {
        int result = Run(method, threads, length, symbols, verify ? 1 : 0);
        if (result != symbols.Length)
            throw new InvalidOperationException($"Ошибка гонки: {Names[method]}");
        return result;
    }
}
