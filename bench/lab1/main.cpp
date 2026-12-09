#include <algorithm> // перемешивание и медиана
#include <array> // времена трёх операций
#include <cstdlib> // запуск скрипта построения графика
#include <filesystem> // каталог результатов
#include <fstream> // запись CSV
#include <string> // пути к файлам
#include <chrono> // монотонные часы
#include <iostream> // вывод csv
#include <numeric> // последовательность ключей
#include <random> // воспроизводимый порядок
#include <stdexcept> // проверка результатов
#include <vector> // входные наборы и повторные замеры
#include "../../atd/HashDictionary.h" // словарь с цепочками
#include "../../atd/TreeDictionary.h" // словарь на AVL

using Clock = std::chrono::steady_clock;

template <class Operation>
double Measure(int count, Operation operation) {
    auto start = Clock::now();
    operation();
    return std::chrono::duration<double, std::nano>(Clock::now() - start).count() / count;
}

std::array<double, 3> Run(IDictionary<int, int> &dictionary, const std::vector<int> &keys,
                          const std::vector<int> &queries, const std::vector<int> &removals) {
    int count = static_cast<int>(keys.size());
    auto add = Measure(count, [&] {
        for (int key : keys)
            dictionary.Add(key, key);
    });
    int found = 0;
    auto find = Measure(static_cast<int>(queries.size()), [&] {
        for (int key : queries)
            found += dictionary.ContainsKey(key);
    });
    auto remove = Measure(count, [&] {
        for (int key : removals)
            dictionary.Remove(key);
    });
    if (found != count || dictionary.GetCount() != 0)
        throw std::logic_error("неожиданный результат операции");
    return {add, find, remove};
}

#ifdef LAB1_PLOT_SCRIPT
// экранируем пути для командной строки на macOS и Linux
std::string QuotePath(const std::string &path) {
    std::string quoted = "'";
    for (char symbol : path) {
        if (symbol == 39)
            quoted += "'\\''";
        else
            quoted += symbol;
    }
    return quoted + "'";
}
#endif

int main(int argc, char **argv) {
    std::ofstream csv;
#ifdef LAB1_PLOT_SCRIPT
    std::filesystem::path results = LAB1_RESULTS_DIR;
    std::filesystem::create_directories(results);
    csv.open(results / "benchmark.csv");
    std::cout << "Замеры запущены..." << std::endl;
#else
    if (argc == 2)
        csv.open(argv[1]);
#endif
#ifdef LAB1_PLOT_SCRIPT
    bool write_csv = true;
#else
    bool write_csv = argc == 2;
#endif
    if (write_csv && !csv) {
        std::cerr << "не удалось открыть CSV\n";
        return 1;
    }
    std::ostream &output = write_csv ? csv : std::cout;
    output << "size,scenario,storage,operation,median_ns,min_ns,max_ns\n";
    for (int stride : {1, 1024}) {
        for (int count : {1000, 4000, 10000, 20000, 50000, 100000, 150000, 200000}) {
            std::mt19937 generator(42);
            std::vector<int> keys(count);
            std::iota(keys.begin(), keys.end(), 0);
            for (int &key : keys)
                key *= stride;
            std::shuffle(keys.begin(), keys.end(), generator);
            auto removals = keys;
            std::shuffle(removals.begin(), removals.end(), generator);

            // половина запросов успешна, промахи следуют тому же шагу ключей
            auto queries = keys;
            for (int key : keys)
                queries.push_back(key + count * stride);
            std::shuffle(queries.begin(), queries.end(), generator);

            std::vector<double> times[3][3];
            for (int repeat = 0; repeat < 5; repeat++) {
                // меняем очередность словарей между повторами
                for (int order = 0; order < 3; order++) {
                    int storage = (repeat + order) % 3;
                    TreeDictionary<int, int> tree;
                    HashDictionary<int, int> hash(storage == 2 ? BucketSizing::Prime : BucketSizing::Doubling);
                    IDictionary<int, int> &dictionary = storage == 0
                        ? static_cast<IDictionary<int, int>&>(tree)
                        : static_cast<IDictionary<int, int>&>(hash);
                    auto result = Run(dictionary, keys, queries, removals);
                    for (int i = 0; i < 3; i++)
                        times[storage][i].push_back(result[i]);
                }
            }

            const char *names[] = {"AVL", "Hash", "HashPrime"};
            const char *operations[] = {"insert", "lookup", "remove"};
            for (int storage = 0; storage < 3; storage++) {
                for (int i = 0; i < 3; i++) {
                    auto &samples = times[storage][i];
                    std::sort(samples.begin(), samples.end());
                    output << count << ',' << (stride == 1 ? "dense" : "stride1024") << ','
                              << names[storage] << ',' << operations[i] << ','
                              << samples[2] << ',' << samples.front() << ',' << samples.back() << '\n';
                }
            }
        }
    }
    if (write_csv) {
        csv.close();
        if (!csv) {
            std::cerr << "не удалось записать CSV\n";
            return 1;
        }
    }
#ifdef LAB1_PLOT_SCRIPT
    // скрипт читает CSV после закрытия файла
    if (std::system((QuotePath(LAB1_PLOT_PYTHON) + " " + QuotePath(LAB1_PLOT_SCRIPT)).c_str()) != 0) {
        std::cerr << "не удалось построить график\n";
        return 1;
    }
    std::cout << "График обновлён: " << (results / "benchmark.svg") << '\n';
#endif

}
