cmake_minimum_required(VERSION 4.0)
project(labs_1_2_sem3)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ЛР-1: тесты структур данных
add_executable(lab1_tests
        tests/lab1/test.cpp
        tests/lab1/testCoreCopy.cpp
        tests/lab1/testAVLTree.cpp
        tests/lab1/testTreeDictionary.cpp
        tests/lab1/testTreeSet.cpp
        tests/lab1/testHashTable.cpp
        tests/lab1/testDictionaries.cpp
        tests/lab1/testTypes.h
        core/DynamicArray.h
        core/LinkedList.h
        core/AVLTree.h
        core/HashTable.h
        atd/KeyAndValue.h
        atd/IDictionary.h
        atd/TreeDictionary.h
        atd/HashDictionary.h
        atd/TreeSet.h
        my_except.h
)
target_compile_options(lab1_tests PRIVATE -fsanitize=address,undefined -g -O1)
target_link_options(lab1_tests PRIVATE -fsanitize=address,undefined)

# ЛР-2: общие исходники игрового окна, тестов и замеров
set(LAB2_LOGIC_SOURCES
        agents/Agent.h
        agents/Agent.cpp
        agents/Heuristic.h
        agents/Heuristic.cpp
        agents/MinimaxAgent.h
        agents/MinimaxAgent.cpp
        agents/AlphaBetaAgent.h
        agents/AlphaBetaAgent.cpp
        agents/MoveCandidates.h
        agents/MoveCandidates.cpp
        game/Coord.h
        game/Symbol.h
        game/Board.h
        game/Board.cpp
        game/Rules.h
        game/Rules.cpp
        game/Positions.h
        game/Positions.cpp
        examples/SamplePositions.h
        examples/SamplePositions.cpp
        metrics/SearchMetrics.h
        metrics/SearchMetrics.cpp
)

# ЛР-2: проверки игровой логики на обоих словарях
add_executable(lab2_tests
        tests/lab2/test.cpp
        tests/lab2/testBoard.cpp
        tests/lab2/testRules.cpp
        tests/lab2/testMoveCandidates.cpp
        tests/lab2/testPositions.cpp
        tests/lab2/testHeuristic.cpp
        tests/lab2/testAgents.cpp
        ${LAB2_LOGIC_SOURCES}
)
target_compile_options(lab2_tests PRIVATE -fsanitize=address,undefined -g -O1)
target_link_options(lab2_tests PRIVATE -fsanitize=address,undefined)

# Окна ЛР-1 и ЛР-2. Тесты можно собрать без wxWidgets.
find_package(wxWidgets QUIET COMPONENTS core base)
if(wxWidgets_FOUND)
    find_package(Threads REQUIRED)
    add_executable(lab MACOSX_BUNDLE
            ui/lab1/Lab1App.cpp
            ui/lab1/Lab1Frame.cpp
            ui/lab1/Lab1Frame.h
            ui/lab1/TreeView.cpp
            ui/lab1/TreeView.h
            ui/lab1/HashView.cpp
            ui/lab1/HashView.h
            ui/lab1/DictionaryCard.h
            ui/lab2/Lab2Frame.cpp
            ui/lab2/Lab2Frame.h
            ui/lab2/BoardView.cpp
            ui/lab2/BoardView.h
            ${LAB2_LOGIC_SOURCES}
    )
    target_link_libraries(lab PRIVATE wxWidgets::wxWidgets Threads::Threads)
else()
    message(STATUS "wxWidgets не найдена. Для цели lab установите wxWidgets и перезагрузите CMake.")
endif()

# ЛР-1: замеры отдельно от окна и тестовой цели с санитайзерами
add_executable(lab1_bench bench/lab1/main.cpp)

# ЛР-2: пакетные замеры игрового поиска без wxWidgets и санитайзеров
add_executable(lab2_bench bench/lab2/main.cpp ${LAB2_LOGIC_SOURCES})
target_compile_definitions(lab2_bench PRIVATE LAB2_RESULTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/results/lab2")

find_package(Python3 QUIET COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    # запускаемая цель для Run в CLion
    add_executable(lab1_bench_plot bench/lab1/main.cpp)
    target_compile_definitions(lab1_bench_plot PRIVATE
            LAB1_PLOT_PYTHON="${Python3_EXECUTABLE}"
            LAB1_PLOT_SCRIPT="${CMAKE_CURRENT_SOURCE_DIR}/scripts/plot_lab1.py"
            LAB1_RESULTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/results/lab1")
endif()
