#include "benchmark.hpp"

#include <chrono>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <utility>

#include "directed_graph.hpp"
#include "dynamic_array.hpp"
#include "graph_algorithms.hpp"

namespace {

std::string formatDouble(double value, int decimals) {
	double factor = 1.0;
	for (int i = 0; i < decimals; ++i) {
		factor *= 10.0;
	}
	long long scaled = static_cast<long long>(std::llround(value * factor));
	bool negative = scaled < 0;
	if (negative) {
		scaled = -scaled;
	}
	long long intPart = scaled / static_cast<long long>(factor);
	long long fracPart = scaled % static_cast<long long>(factor);

	std::ostringstream oss;
	if (negative) {
		oss << "-";
	}
	oss << intPart << ".";
	std::string fracStr = std::to_string(fracPart);
	while (static_cast<int>(fracStr.size()) < decimals) {
		fracStr = "0" + fracStr;
	}
	oss << fracStr;
	return oss.str();
}

std::string padLeft(const std::string& text, std::size_t width) {
	if (text.size() >= width) {
		return text;
	}
	return std::string(width - text.size(), ' ') + text;
}

DirectedGraph<int, int> buildShuffledSparseGraph(
	std::size_t vertexCount,
	std::size_t edgeCount,
	unsigned int seed,
	int& outSource,
	int& outTarget
) {
	DirectedGraph<int, int> graph;
	if (vertexCount == 0) {
		outSource = 0;
		outTarget = 0;
		return graph;
	}

	DynamicArray<int> ids;
	ids.reserve(vertexCount);
	for (std::size_t i = 0; i < vertexCount; ++i) {
		ids.pushBack(static_cast<int>(i));
	}

	std::mt19937 rng(seed);
	for (std::size_t i = vertexCount; i > 1; --i) {
		std::uniform_int_distribution<std::size_t> d(0, i - 1);
		std::size_t j = d(rng);
		std::swap(ids[i - 1], ids[j]);
	}

	for (std::size_t i = 0; i < vertexCount; ++i) {
		graph.addVertex(ids[i]);
	}

	std::uniform_int_distribution<int> wSpine(1, 3);
	std::uniform_int_distribution<int> wExtra(5000, 15000);
	std::uniform_int_distribution<std::size_t> vDist(0, vertexCount - 1);

	std::size_t added = 0;
	for (std::size_t i = 0; i + 1 < vertexCount && added < edgeCount; ++i) {
		if (graph.addEdge(ids[i], ids[i + 1], wSpine(rng))) {
			++added;
		}
	}

	std::size_t attempts = 0;
	std::size_t maxAttempts = edgeCount * 10 + 100;
	while (added < edgeCount && attempts < maxAttempts) {
		++attempts;
		std::size_t u = vDist(rng);
		std::size_t v = vDist(rng);
		if (u == v) {
			continue;
		}
		if (graph.addEdge(ids[u], ids[v], wExtra(rng))) {
			++added;
		}
	}

	outSource = ids[0];
	outTarget = ids[vertexCount - 1];
	return graph;
}

long long checksumResult(const ShortestPathResult<int, int>& res, std::size_t n) {
	long long total = 0;
	for (std::size_t i = 0; i < n; ++i) {
		int v = static_cast<int>(i);
		if (res.isReachable(v)) {
			total += res.getDistance(v);
		}
	}
	return total;
}

struct BenchmarkRow {
	std::size_t vertices;
	std::size_t edges;
	double heapMs;
	double arrayMs;
	double bellmanMs;
	double speedupVsArray;
	double speedupVsBellman;
};

}

void runBenchmark(const std::string& csvFilename) {
	std::cout << "\033[36m=== Бенчмарк алгоритмов поиска кратчайших путей (разреженные графы) ===\033[0m\n";

	const std::size_t sizes[] = {250, 500, 1000, 1500, 2500};
	const std::size_t sizeCount = sizeof(sizes) / sizeof(sizes[0]);
	const std::size_t avgDegree = 4;
	const int runs = 5;

	int warmupSource = 0;
	int warmupTarget = 0;
	DirectedGraph<int, int> warmupGraph = buildShuffledSparseGraph(150, 600, 777, warmupSource, warmupTarget);
	volatile long long sink = 0;
	ShortestPathResult<int, int> w1 = dijkstraHeap(warmupGraph, warmupSource);
	if (w1.isReachable(warmupTarget)) {
		sink = sink + w1.getDistance(warmupTarget);
	}
	ShortestPathResult<int, int> w2 = dijkstraArray(warmupGraph, warmupSource);
	if (w2.isReachable(warmupTarget)) {
		sink = sink + w2.getDistance(warmupTarget);
	}
	ShortestPathResult<int, int> w3 = bellmanFord(warmupGraph, warmupSource);
	if (w3.isReachable(warmupTarget)) {
		sink = sink + w3.getDistance(warmupTarget);
	}

	DynamicArray<BenchmarkRow> rows;
	rows.reserve(sizeCount);

	for (std::size_t idx = 0; idx < sizeCount; ++idx) {
		std::size_t vCount = sizes[idx];
		std::size_t eCount = vCount * avgDegree;
		unsigned int seed = static_cast<unsigned int>(1000 + idx * 37);

		int source = 0;
		int target = 0;
		DirectedGraph<int, int> graph = buildShuffledSparseGraph(vCount, eCount, seed, source, target);

		auto t0 = std::chrono::steady_clock::now();
		for (int r = 0; r < runs; ++r) {
			ShortestPathResult<int, int> res = dijkstraHeap(graph, source);
			if (res.isReachable(target)) {
				sink = sink + res.getDistance(target);
			}
		}
		auto t1 = std::chrono::steady_clock::now();
		double heapMs = std::chrono::duration<double, std::milli>(t1 - t0).count() / runs;

		auto t2 = std::chrono::steady_clock::now();
		for (int r = 0; r < runs; ++r) {
			ShortestPathResult<int, int> res = dijkstraArray(graph, source);
			if (res.isReachable(target)) {
				sink = sink + res.getDistance(target);
			}
		}
		auto t3 = std::chrono::steady_clock::now();
		double arrayMs = std::chrono::duration<double, std::milli>(t3 - t2).count() / runs;

		auto t4 = std::chrono::steady_clock::now();
		for (int r = 0; r < runs; ++r) {
			ShortestPathResult<int, int> res = bellmanFord(graph, source);
			if (res.isReachable(target)) {
				sink = sink + res.getDistance(target);
			}
		}
		auto t5 = std::chrono::steady_clock::now();
		double bfMs = std::chrono::duration<double, std::milli>(t5 - t4).count() / runs;

		long long heapCheck = checksumResult(dijkstraHeap(graph, source), vCount);
		long long arrayCheck = checksumResult(dijkstraArray(graph, source), vCount);
		long long bfCheck = checksumResult(bellmanFord(graph, source), vCount);
		if (heapCheck != arrayCheck || heapCheck != bfCheck) {
			std::cout << "\033[31mОшибка консистентности результатов на V=" << vCount << "\033[0m\n";
			return;
		}
		sink = sink + heapCheck;

		BenchmarkRow row;
		row.vertices = vCount;
		row.edges = graph.edgeCount();
		row.heapMs = heapMs;
		row.arrayMs = arrayMs;
		row.bellmanMs = bfMs;
		row.speedupVsArray = heapMs > 0.0 ? arrayMs / heapMs : 0.0;
		row.speedupVsBellman = heapMs > 0.0 ? bfMs / heapMs : 0.0;
		rows.pushBack(row);
	}

	std::cout << "Среднее время 1 запуска (" << runs << " прогонов), ускорение относительно Дейкстры с кучей:\n";
	const std::string border = "+------+-------+------------+------------+------------+----------+----------+";
	std::cout << border << "\n";
	std::cout << "|    V |     E |  Heap (ms) | Array (ms) |  B-F (ms)  | vs Array |  vs B-F  |\n";
	std::cout << border << "\n";
	for (std::size_t i = 0; i < rows.size(); ++i) {
		const BenchmarkRow& r = rows[i];
		std::cout << "| " << padLeft(std::to_string(r.vertices), 4)
			<< " | " << padLeft(std::to_string(r.edges), 5)
			<< " | " << padLeft(formatDouble(r.heapMs, 3), 10)
			<< " | " << padLeft(formatDouble(r.arrayMs, 3), 10)
			<< " | " << padLeft(formatDouble(r.bellmanMs, 3), 10)
			<< " | " << padLeft(formatDouble(r.speedupVsArray, 2) + "x", 8)
			<< " | " << padLeft(formatDouble(r.speedupVsBellman, 2) + "x", 8)
			<< " |\n";
	}
	std::cout << border << "\n";
	std::cout << "\033[32mПроверка консистентности по всем вершинам пройдена (контрольная сумма: "
		<< static_cast<long long>(sink) << ")\033[0m\n";

	std::ofstream csv(csvFilename);
	if (!csv.is_open()) {
		std::cout << "\033[33mПредупреждение: не удалось открыть файл " << csvFilename << " для записи.\033[0m\n";
		return;
	}
	csv << "vertices,edges,dijkstra_heap_ms,dijkstra_array_ms,bellman_ford_ms,speedup_vs_array,speedup_vs_bellman\n";
	for (std::size_t i = 0; i < rows.size(); ++i) {
		const BenchmarkRow& r = rows[i];
		csv << r.vertices << ","
			<< r.edges << ","
			<< formatDouble(r.heapMs, 4) << ","
			<< formatDouble(r.arrayMs, 4) << ","
			<< formatDouble(r.bellmanMs, 4) << ","
			<< formatDouble(r.speedupVsArray, 3) << ","
			<< formatDouble(r.speedupVsBellman, 3) << "\n";
	}
	csv.close();
	std::cout << "\033[32mРезультаты сохранены в " << csvFilename << "\033[0m\n";
}
