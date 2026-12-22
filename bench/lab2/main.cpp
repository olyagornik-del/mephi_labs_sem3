#include <array> // четыре сочетания алгоритма и словаря
#include <chrono> // лимит времени одного поиска
#include <cstddef> // индекс конфигурации
#include <exception> // обработка ошибок измерения и записи
#include <filesystem> // путь и каталог CSV
#include <fstream> // запись результатов
#include <iomanip> // единая точность вывода времени
#include <iostream> // ход замеров и сообщения об ошибках
#include <memory> // отдельное хранилище для каждого поиска
#include <sstream> // собирает полную серию перед записью
#include <stdexcept> // ошибки записи CSV
#include <utility> // передаёт владение словарём доске
#include "../../agents/AlphaBetaAgent.h" // поиск с отсечениями
#include "../../agents/MinimaxAgent.h" // полный перебор для сравнения
#include "../../atd/HashDictionary.h" // хеш-словарь со штатным ростом
#include "../../atd/TreeDictionary.h" // AVL-словарь
#include "../../examples/SamplePositions.h" // готовые позиции для замеров
#include "../../game/Positions.h" // восстановление истории перед каждым прогоном
#include "../../metrics/SearchMetrics.h" // тот же замер, что в игровом окне

namespace {
constexpr int repeat_count = 5;
constexpr std::chrono::seconds search_limit{60};

struct Configuration {
    bool minimax;
    bool hash;
};

constexpr std::array<Configuration, 4> configurations{{
    {true, false}, {false, false}, {true, true}, {false, true},
}};

MeasuredSearch RunSearch(const Position &position, Configuration config, int depth) {
    std::unique_ptr<IDictionary<Coord, Symbol>> storage;
    if (config.hash)
        storage = std::make_unique<HashDictionary<Coord, Symbol, CoordHash>>();
    else
        storage = std::make_unique<TreeDictionary<Coord, Symbol>>();

    const auto board = CreatePositionBoard(position, std::move(storage));
    const Symbol player = position.moves.size() % 2 == 0 ? Symbol::X : Symbol::O;
    if (config.minimax)
        return MeasureSearch(MinimaxAgent(player, depth, search_limit), *board);
    return MeasureSearch(AlphaBetaAgent(player, depth, search_limit), *board);
}

void WriteRun(std::ostream &csv, const Position &position, Configuration config,
              int depth, int repeat, const MeasuredSearch &search) {
    csv << position.id << ',' << position.moves.size() << ','
        << (config.minimax ? "minimax" : "alpha_beta") << ','
        << (config.hash ? "Hash" : "AVL") << ',' << depth << ',' << repeat << ','
        << search.milliseconds << ',';
    if (search.timed_out) {
        csv << ",,,,timeout\n";
        return;
    }

    const auto &result = search.result;
    csv << result.visited_nodes << ',' << result.score << ',';
    if (result.move)
        csv << result.move->x << ',' << result.move->y;
    else
        csv << ',';
    csv << ",ok\n";
}
}

int main(int argc, char **argv) {
    if (argc > 2) {
        std::cerr << "Использование: lab2_bench [путь к benchmark.csv]\n";
        return 2;
    }

    try {
        std::filesystem::path destination = LAB2_RESULTS_DIR "/benchmark.csv";
        if (argc == 2)
            destination = argv[1];
        if (destination.has_parent_path())
            std::filesystem::create_directories(destination.parent_path());

        std::ostringstream csv;
        csv << "position,stones,algorithm,storage,depth,repeat,time_ms,nodes,score,x,y,status\n";
        csv << std::fixed << std::setprecision(6);
        for (const Position &position : GetSamplePositions()) {
            std::cout << "Замеры для " << position.id << std::endl;
            for (int depth = 1; depth <= 3; ++depth) {
                for (const auto config : configurations)
                    RunSearch(position, config, depth); // разогрев без записи в CSV

                for (int repeat = 1; repeat <= repeat_count; ++repeat) {
                    for (std::size_t order = 0; order < configurations.size(); ++order) {
                        // циклический сдвиг меняет порядок между повторами
                        const auto config = configurations[(order + repeat - 1) % configurations.size()];
                        const auto search = RunSearch(position, config, depth);
                        WriteRun(csv, position, config, depth, repeat, search);
                    }
                }
            }
        }

        std::ofstream output(destination);
        output << csv.str();
        output.close();
        if (!output)
            throw std::runtime_error("не удалось записать CSV");
        std::cout << "Результаты сохранены в " << destination << '\n';
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
