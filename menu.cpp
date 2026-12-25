#include "menu.hpp"

#include <chrono>
#include <climits>
#include <cstddef>
#include <exception>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "benchmark.hpp"
#include "directed_graph.hpp"
#include "domain_types.hpp"
#include "graph_algorithms.hpp"
#include "graph_generator.hpp"
#include "tests.hpp"

namespace {

bool readInt(const std::string& prompt, int& outValue) {
	while (true) {
		std::cout << prompt;
		std::string line;
		if (!std::getline(std::cin, line)) {
			std::cout << "\n\033[33mВвод завершён. Выход.\033[0m\n";
			return false;
		}
		std::istringstream iss(line);
		long long parsed = 0;
		char extra = '\0';
		if (!(iss >> parsed) || (iss >> extra)) {
			std::cout << "\033[31mОшибка: введите целое число без лишних символов.\033[0m\n";
			continue;
		}
		if (parsed < INT_MIN || parsed > INT_MAX) {
			std::cout << "\033[31mОшибка: число выходит за границы типа int.\033[0m\n";
			continue;
		}
		outValue = static_cast<int>(parsed);
		return true;
	}
}

void runTransportDemo() {
	std::cout << "\033[36m=== Демонстрация: транспортная сеть станций (Station + TravelTime) ===\033[0m\n";

	DirectedGraph<Station, TravelTime> metro;
	Station s1(1, "Киевская");
	Station s2(2, "Парк Культуры");
	Station s3(3, "Октябрьская");
	Station s4(4, "Павелецкая");
	Station s5(5, "Таганская");
	Station s6(6, "Курская");

	metro.addVertex(s1);
	metro.addVertex(s2);
	metro.addVertex(s3);
	metro.addVertex(s4);
	metro.addVertex(s5);
	metro.addVertex(s6);

	metro.addEdge(s1, s2, TravelTime(0, 6));
	metro.addEdge(s2, s3, TravelTime(0, 5));
	metro.addEdge(s3, s4, TravelTime(0, 7));
	metro.addEdge(s4, s5, TravelTime(0, 4));
	metro.addEdge(s5, s6, TravelTime(0, 6));
	metro.addEdge(s1, s3, TravelTime(0, 15));
	metro.addEdge(s2, s5, TravelTime(0, 20));
	metro.addEdge(s6, s4, TravelTime(0, 9));

	metro.print(std::cout);
	std::cout << "\n";

	ShortestPathResult<Station, TravelTime> paths = dijkstraHeap(metro, s1, TravelTime(0));
	paths.print(std::cout);
	std::cout << "\n";

	SccResult<Station> scc = findStronglyConnectedComponents(metro);
	scc.print(std::cout);
	std::cout << "\n";

	TopologicalSortResult<Station> topo = topologicalSort(metro);
	topo.print(std::cout);
}

void printMenuHeader(const DirectedGraph<int, int>& graph) {
	std::cout << "\n\033[36m==================================================\033[0m\n";
	std::cout << "\033[36m  ЛР №3: Алгоритмы на ориентированных графах\033[0m\n";
	std::cout << "  Текущий граф: вершин = \033[32m" << graph.vertexCount()
		<< "\033[0m, дуг = \033[32m" << graph.edgeCount() << "\033[0m\n";
	std::cout << "\033[36m==================================================\033[0m\n";
	std::cout << "  1. Показать текущий граф\n";
	std::cout << "  2. Добавить вершину\n";
	std::cout << "  3. Удалить вершину\n";
	std::cout << "  4. Добавить дугу\n";
	std::cout << "  5. Изменить вес дуги\n";
	std::cout << "  6. Удалить дугу\n";
	std::cout << "  7. Сгенерировать случайный граф\n";
	std::cout << "  8. Очистить граф\n";
	std::cout << "  9. Поиск кратчайших путей (Дейкстра / Беллман-Форд)\n";
	std::cout << " 10. Поиск компонент сильной связности (Косарайю)\n";
	std::cout << " 11. Топологическое упорядочение (Кан)\n";
	std::cout << " 12. Демонстрация на транспортной сети (Station + TravelTime)\n";
	std::cout << " 13. Запустить автоматические тесты\n";
	std::cout << " 14. Запустить бенчмарк и выгрузить CSV\n";
	std::cout << "  0. Выход\n";
}

}

void runMenu() {
	DirectedGraph<int, int> graph;

	while (true) {
		printMenuHeader(graph);
		int choice = -1;
		if (!readInt("Выберите пункт меню: ", choice)) {
			return;
		}

		try {
			if (choice == 0) {
				std::cout << "\033[32mЗавершение работы.\033[0m\n";
				return;
			} else if (choice == 1) {
				graph.print(std::cout);
			} else if (choice == 2) {
				int v = 0;
				if (!readInt("Введите номер вершины: ", v)) {
					return;
				}
				if (graph.addVertex(v)) {
					std::cout << "\033[32mВершина " << v << " добавлена.\033[0m\n";
				} else {
					std::cout << "\033[33mВершина " << v << " уже существует.\033[0m\n";
				}
			} else if (choice == 3) {
				int v = 0;
				if (!readInt("Введите номер вершины для удаления: ", v)) {
					return;
				}
				if (graph.removeVertex(v)) {
					std::cout << "\033[32mВершина " << v << " удалена.\033[0m\n";
				} else {
					std::cout << "\033[33mВершина " << v << " не найдена.\033[0m\n";
				}
			} else if (choice == 4) {
				int from = 0;
				int to = 0;
				int weight = 0;
				if (!readInt("От вершины: ", from)) {
					return;
				}
				if (!readInt("К вершине: ", to)) {
					return;
				}
				if (!readInt("Вес дуги: ", weight)) {
					return;
				}
				if (graph.addEdge(from, to, weight)) {
					std::cout << "\033[32mДуга " << from << " -> " << to << " [" << weight << "] добавлена.\033[0m\n";
				} else {
					std::cout << "\033[33mДуга " << from << " -> " << to << " уже существует.\033[0m\n";
				}
			} else if (choice == 5) {
				int from = 0;
				int to = 0;
				int weight = 0;
				if (!readInt("От вершины: ", from)) {
					return;
				}
				if (!readInt("К вершине: ", to)) {
					return;
				}
				if (!readInt("Новый вес дуги: ", weight)) {
					return;
				}
				graph.updateEdgeWeight(from, to, weight);
				std::cout << "\033[32mВес дуги обновлён.\033[0m\n";
			} else if (choice == 6) {
				int from = 0;
				int to = 0;
				if (!readInt("От вершины: ", from)) {
					return;
				}
				if (!readInt("К вершине: ", to)) {
					return;
				}
				if (graph.removeEdge(from, to)) {
					std::cout << "\033[32mДуга удалена.\033[0m\n";
				} else {
					std::cout << "\033[33mДуга не найдена.\033[0m\n";
				}
			} else if (choice == 7) {
				int mode = 0;
				int vCount = 0;
				int eCount = 0;
				int minW = 0;
				int maxW = 0;
				int seed = 0;
				if (!readInt("Тип графа (1 — общий орграф, 2 — ациклический DAG): ", mode)) {
					return;
				}
				if (mode != 1 && mode != 2) {
					std::cout << "\033[31mНеверный режим генерации.\033[0m\n";
					continue;
				}
				if (!readInt("Число вершин (0..5000): ", vCount)) {
					return;
				}
				if (vCount < 0 || vCount > 5000) {
					std::cout << "\033[31mЧисло вершин должно быть от 0 до 5000.\033[0m\n";
					continue;
				}
				if (!readInt("Число дуг (0..100000): ", eCount)) {
					return;
				}
				if (eCount < 0 || eCount > 100000) {
					std::cout << "\033[31mЧисло дуг должно быть от 0 до 100000.\033[0m\n";
					continue;
				}
				if (!readInt("Минимальный вес дуги: ", minW)) {
					return;
				}
				if (!readInt("Максимальный вес дуги: ", maxW)) {
					return;
				}
				if (!readInt("Начальное зерно генератора: ", seed)) {
					return;
				}
				if (mode == 1) {
					graph = generateRandomGraph(
						static_cast<std::size_t>(vCount),
						static_cast<std::size_t>(eCount),
						minW,
						maxW,
						static_cast<unsigned int>(seed)
					);
				} else {
					graph = generateRandomDag(
						static_cast<std::size_t>(vCount),
						static_cast<std::size_t>(eCount),
						minW,
						maxW,
						static_cast<unsigned int>(seed)
					);
				}
				std::cout << "\033[32mГраф сгенерирован: вершин = " << graph.vertexCount()
					<< ", дуг = " << graph.edgeCount() << "\033[0m\n";
			} else if (choice == 8) {
				graph.clear();
				std::cout << "\033[32mГраф очищен.\033[0m\n";
			} else if (choice == 9) {
				if (graph.isEmpty()) {
					std::cout << "\033[33mГраф пуст. Добавьте или сгенерируйте вершины.\033[0m\n";
					continue;
				}
				int algo = 0;
				int start = 0;
				if (!readInt("Режим (1 — Дейкстра/куча, 2 — Дейкстра/массив, 3 — Беллман-Форд, 4 — сравнить все): ", algo)) {
					return;
				}
				if (algo < 1 || algo > 4) {
					std::cout << "\033[31mНеверный выбор алгоритма.\033[0m\n";
					continue;
				}
				if (!readInt("Стартовая вершина: ", start)) {
					return;
				}
				if (algo == 4) {
					auto t0 = std::chrono::steady_clock::now();
					ShortestPathResult<int, int> rHeap = dijkstraHeap(graph, start);
					auto t1 = std::chrono::steady_clock::now();
					ShortestPathResult<int, int> rArr = dijkstraArray(graph, start);
					auto t2 = std::chrono::steady_clock::now();
					ShortestPathResult<int, int> rBf = bellmanFord(graph, start);
					auto t3 = std::chrono::steady_clock::now();

					double heapMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
					double arrMs = std::chrono::duration<double, std::milli>(t2 - t1).count();
					double bfMs = std::chrono::duration<double, std::milli>(t3 - t2).count();

					bool allMatch = !rBf.hasNegativeCycle();
					if (allMatch) {
						graph.forEachVertex([&](const int& v) {
							if (!allMatch) {
								return;
							}
							bool reachH = rHeap.isReachable(v);
							if (reachH != rArr.isReachable(v) || reachH != rBf.isReachable(v)) {
								allMatch = false;
								return;
							}
							if (reachH) {
								int d = rHeap.getDistance(v);
								if (d != rArr.getDistance(v) || d != rBf.getDistance(v)) {
									allMatch = false;
								}
							}
						});
					}

					rHeap.print(std::cout);
					std::cout << "\033[36mСравнение времени на текущем графе:\033[0m\n";
					std::cout << "  Дейкстра (куча):   \033[32m" << heapMs << " мс\033[0m\n";
					std::cout << "  Дейкстра (массив): \033[32m" << arrMs << " мс\033[0m\n";
					std::cout << "  Беллман-Форд:      \033[32m" << bfMs << " мс\033[0m\n";
					if (allMatch) {
						std::cout << "\033[32mПроверка консистентности: результаты всех 3 алгоритмов совпали.\033[0m\n";
					} else {
						std::cout << "\033[31mОшибка консистентности: результаты алгоритмов разошлись.\033[0m\n";
					}
				} else {
					auto t0 = std::chrono::steady_clock::now();
					ShortestPathResult<int, int> res =
						(algo == 1) ? dijkstraHeap(graph, start)
						: (algo == 2) ? dijkstraArray(graph, start)
						: bellmanFord(graph, start);
					auto t1 = std::chrono::steady_clock::now();
					double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
					res.print(std::cout);
					std::cout << "\033[36mВремя выполнения: \033[32m" << ms << " мс\033[0m\n";
				}
			} else if (choice == 10) {
				auto t0 = std::chrono::steady_clock::now();
				SccResult<int> res = findStronglyConnectedComponents(graph);
				auto t1 = std::chrono::steady_clock::now();
				double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
				res.print(std::cout);
				std::cout << "\033[36mВремя выполнения: \033[32m" << ms << " мс\033[0m\n";
			} else if (choice == 11) {
				auto t0 = std::chrono::steady_clock::now();
				TopologicalSortResult<int> res = topologicalSort(graph);
				auto t1 = std::chrono::steady_clock::now();
				double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
				res.print(std::cout);
				std::cout << "\033[36mВремя выполнения: \033[32m" << ms << " мс\033[0m\n";
			} else if (choice == 12) {
				runTransportDemo();
			} else if (choice == 13) {
				runAllTests();
			} else if (choice == 14) {
				runBenchmark();
			} else {
				std::cout << "\033[31mНеизвестный пункт меню.\033[0m\n";
			}
		} catch (const std::exception& ex) {
			std::cout << "\033[31mОшибка: " << ex.what() << "\033[0m\n";
		}
	}
}
