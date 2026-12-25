#include "tests.hpp"

#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#include "directed_graph.hpp"
#include "domain_types.hpp"
#include "dynamic_array.hpp"
#include "graph_algorithms.hpp"
#include "graph_generator.hpp"
#include "graph_storage.hpp"
#include "min_heap.hpp"

namespace {

void checkCondition(bool condition, const char* expr, const char* file, int line) {
	if (!condition) {
		std::cerr << "\033[31m[FAIL] " << expr << " (" << file << ":" << line << ")\033[0m\n";
		std::exit(1);
	}
}

#define CHECK(expr) checkCondition(static_cast<bool>(expr), #expr, __FILE__, __LINE__)

class StrictKey {
	private:
		int value;

	public:
		explicit StrictKey(int v) noexcept : value(v) {}
		StrictKey(const StrictKey& other) noexcept = default;
		StrictKey(StrictKey&& other) noexcept = default;
		~StrictKey() noexcept = default;

		StrictKey& operator=(const StrictKey& other) = delete;
		StrictKey& operator=(StrictKey&& other) = delete;

		int get() const noexcept {
			return value;
		}

		bool operator<(const StrictKey& other) const noexcept {
			return value < other.value;
		}
};

std::ostream& operator<<(std::ostream& os, const StrictKey& key) {
	os << "K" << key.get();
	return os;
}

class MemoryTracker {
	private:
		int id;

	public:
		static int activeCount;
		static int copyCount;
		static int failCopyAt;

		static void resetCounters(int failAt = -1) noexcept {
			copyCount = 0;
			failCopyAt = failAt;
		}

		explicit MemoryTracker(int value) : id(value) {
			++activeCount;
		}

		MemoryTracker(const MemoryTracker& other) : id(other.id) {
			++copyCount;
			if (failCopyAt > 0 && copyCount == failCopyAt) {
				throw std::runtime_error("Simulated copy failure");
			}
			++activeCount;
		}

		MemoryTracker(MemoryTracker&& other) noexcept : id(other.id) {
			++activeCount;
		}

		~MemoryTracker() noexcept {
			--activeCount;
		}

		MemoryTracker& operator=(const MemoryTracker& other) {
			if (this == &other) {
				return *this;
			}
			++copyCount;
			if (failCopyAt > 0 && copyCount == failCopyAt) {
				throw std::runtime_error("Simulated copy assignment failure");
			}
			id = other.id;
			return *this;
		}

		MemoryTracker& operator=(MemoryTracker&& other) noexcept {
			if (this == &other) {
				return *this;
			}
			id = other.id;
			return *this;
		}

		int getId() const noexcept {
			return id;
		}

		bool operator<(const MemoryTracker& other) const noexcept {
			return id < other.id;
		}
};

int MemoryTracker::activeCount = 0;
int MemoryTracker::copyCount = 0;
int MemoryTracker::failCopyAt = -1;

void test01EmptyAndBasicGraphOperations() {
	DynamicArray<std::string> arr;
	arr.pushBack("alpha");
	arr.pushBack("beta");
	arr.pushBack("gamma");
	arr.pushBack("delta");
	arr.pushBack(arr[0]);
	CHECK(arr.size() == 5);
	CHECK(arr[0] == "alpha");
	CHECK(arr[4] == "alpha");
	arr.insertAt(2, arr[1]);
	CHECK(arr.size() == 6);
	CHECK(arr[2] == "beta");
	arr.removeAt(2);
	CHECK(arr.size() == 5);
	CHECK(arr.front() == "alpha");
	CHECK(arr.back() == "alpha");

	DirectedGraph<std::string, int> graph;
	CHECK(graph.isEmpty());
	std::ostringstream ossEmptyGraph;
	graph.print(ossEmptyGraph);
	CHECK(ossEmptyGraph.str().find("\033[") == std::string::npos);
	CHECK(ossEmptyGraph.str().find("пуст") != std::string::npos);
	CHECK(graph.vertexCount() == 0);
	CHECK(graph.edgeCount() == 0);
	CHECK(!graph.hasVertex("A"));
	CHECK(!graph.hasEdge("A", "B"));
	CHECK(!graph.removeVertex("A"));
	CHECK(!graph.removeEdge("A", "B"));

	std::string a = "A";
	CHECK(graph.addVertex(a));
	CHECK(!graph.addVertex(a));
	CHECK(graph.addVertex(std::string("B")));
	CHECK(graph.addVertex(std::string("C")));
	CHECK(!graph.isEmpty());
	CHECK(graph.vertexCount() == 3);
	CHECK(graph.hasVertex("A"));
	CHECK(graph.hasVertex("B"));
	CHECK(graph.hasVertex("C"));

	CHECK(graph.addEdge("A", "B", 10));
	CHECK(graph.addEdge("C", "A", graph.getEdgeWeight("A", "B")));
	CHECK(graph.getEdgeWeight("C", "A") == 10);
	CHECK(graph.removeEdge("C", "A"));
	CHECK(!graph.addEdge("A", "B", 20));
	CHECK(graph.getEdgeWeight("A", "B") == 10);
	graph.updateEdgeWeight("A", "B", 15);
	CHECK(graph.getEdgeWeight("A", "B") == 15);
	int newW = 12;
	graph.updateEdgeWeight("A", "B", std::move(newW));
	CHECK(graph.getEdgeWeight("A", "B") == 12);

	int w = 7;
	CHECK(graph.addEdge("B", "C", std::move(w)));
	CHECK(graph.addEdge("A", "A", 0));
	CHECK(graph.edgeCount() == 3);
	CHECK(graph.outDegree("A") == 2);
	CHECK(graph.inDegree("A") == 1);
	CHECK(graph.outDegree("B") == 1);
	CHECK(graph.inDegree("B") == 1);
	CHECK(graph.outDegree("C") == 0);
	CHECK(graph.inDegree("C") == 1);

	CHECK(graph.removeEdge("A", "A"));
	CHECK(!graph.removeEdge("A", "A"));
	CHECK(graph.edgeCount() == 2);

	CHECK(graph.removeVertex("B"));
	CHECK(!graph.hasVertex("B"));
	CHECK(!graph.hasEdge("A", "B"));
	CHECK(!graph.hasEdge("B", "C"));
	CHECK(graph.vertexCount() == 2);
	CHECK(graph.edgeCount() == 0);

	CHECK(graph.addEdge("A", "C", 5));
	CHECK(graph.addEdge("C", "A", 9));
	CHECK(graph.addEdge("A", "A", 1));
	CHECK(graph.removeVertex("A"));
	CHECK(!graph.hasVertex("A"));
	CHECK(graph.vertexCount() == 1);
	CHECK(graph.edgeCount() == 0);
	CHECK(graph.hasVertex("C"));

	CHECK(graph.addVertex("D"));
	CHECK(graph.addEdge("C", "D", 4));
	CHECK(graph.removeVertex("D"));
	CHECK(!graph.hasVertex("D"));
	CHECK(graph.vertexCount() == 1);
	CHECK(graph.edgeCount() == 0);

	CHECK(graph.addVertex("E"));
	CHECK(graph.addEdge("C", "E", 8));
	std::size_t visitedVertices = 0;
	graph.forEachVertex([&](const auto& v) {
		static_assert(std::is_const_v<std::remove_reference_t<decltype(v)>>, "vertex callback must be const");
		++visitedVertices;
	});
	CHECK(visitedVertices == 2);

	std::size_t visitedOut = 0;
	graph.forEachOutgoingEdge("C", [&](const auto& to, const auto& weight) {
		static_assert(std::is_const_v<std::remove_reference_t<decltype(to)>>, "target callback must be const");
		static_assert(std::is_const_v<std::remove_reference_t<decltype(weight)>>, "weight callback must be const");
		++visitedOut;
	});
	CHECK(visitedOut == 1);

	std::size_t visitedEdges = 0;
	graph.forEachEdge([&](const auto& from, const auto& to, const auto& weight) {
		static_assert(std::is_const_v<std::remove_reference_t<decltype(from)>>, "from callback must be const");
		static_assert(std::is_const_v<std::remove_reference_t<decltype(to)>>, "to callback must be const");
		static_assert(std::is_const_v<std::remove_reference_t<decltype(weight)>>, "edge weight callback must be const");
		++visitedEdges;
	});
	CHECK(visitedEdges == 1);

	CHECK(graph.removeVertex("E"));
	CHECK(graph.removeVertex("C"));
	CHECK(graph.isEmpty());
	CHECK(graph.vertexCount() == 0);
	CHECK(graph.edgeCount() == 0);

	graph.clear();
	CHECK(graph.isEmpty());
	CHECK(graph.vertexCount() == 0);
	CHECK(graph.edgeCount() == 0);

	std::cout << "\033[32m[OK]\033[0m Тест 01: Пустой граф, базовые операции, дубликаты, самоссылка и rvalue-вставка\n";
}

void test02ExceptionsAndBoundaryCases() {
	DynamicArray<int> arr;
	bool caught = false;
	try {
		arr.popBack();
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	caught = false;
	try {
		(void)arr.at(0);
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	caught = false;
	try {
		(void)arr.front();
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	caught = false;
	try {
		(void)arr.back();
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	caught = false;
	try {
		arr.insertAt(1, 42);
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	caught = false;
	try {
		arr.removeAt(0);
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	MinHeap<int> heap;
	caught = false;
	try {
		(void)heap.peek();
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	caught = false;
	try {
		(void)heap.extractMin();
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	DirectedGraph<int, int> graph;
	caught = false;
	try {
		graph.addEdge(1, 2, 5);
	} catch (const std::out_of_range& ex) {
		CHECK(std::string(ex.what()).find("AdjacencyList") == std::string::npos);
		caught = true;
	}
	CHECK(caught);

	caught = false;
	try {
		graph.updateEdgeWeight(1, 2, 5);
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	caught = false;
	try {
		(void)graph.outDegree(1);
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	caught = false;
	try {
		(void)graph.inDegree(1);
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	caught = false;
	try {
		graph.forEachOutgoingEdge(1, [](const int&, const int&) {});
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	graph.addVertex(1);
	graph.addVertex(2);
	caught = false;
	try {
		(void)graph.getEdgeWeight(1, 2);
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	caught = false;
	try {
		graph.updateEdgeWeight(1, 2, 10);
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	caught = false;
	try {
		(void)dijkstraHeap(graph, 99);
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	caught = false;
	try {
		(void)dijkstraArray(graph, 99);
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	caught = false;
	try {
		(void)bellmanFord(graph, 99);
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	ShortestPathResult<int, int> unreachRes = dijkstraHeap(graph, 1);
	CHECK(!unreachRes.isReachable(2));
	CHECK(unreachRes.getPath(2).isEmpty());

	caught = false;
	try {
		(void)unreachRes.getDistance(2);
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	caught = false;
	try {
		(void)unreachRes.getPath(99);
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	SccResult<int> sccRes = findStronglyConnectedComponents(graph);
	caught = false;
	try {
		(void)sccRes.getComponent(99);
	} catch (const std::out_of_range&) {
		caught = true;
	}
	CHECK(caught);

	graph.addEdge(1, 2, -5);
	caught = false;
	try {
		(void)dijkstraHeap(graph, 1);
	} catch (const std::invalid_argument&) {
		caught = true;
	}
	CHECK(caught);

	caught = false;
	try {
		(void)dijkstraArray(graph, 1);
	} catch (const std::invalid_argument&) {
		caught = true;
	}
	CHECK(caught);

	graph.addEdge(2, 1, -1);
	ShortestPathResult<int, int> bfRes = bellmanFord(graph, 1);
	CHECK(bfRes.hasNegativeCycle());
	caught = false;
	try {
		(void)bfRes.getDistance(2);
	} catch (const std::logic_error&) {
		caught = true;
	}
	CHECK(caught);

	caught = false;
	try {
		(void)bfRes.getPath(2);
	} catch (const std::logic_error&) {
		caught = true;
	}
	CHECK(caught);

	caught = false;
	try {
		(void)generateRandomGraph(5, 5, 10, 1, 1);
	} catch (const std::invalid_argument&) {
		caught = true;
	}
	CHECK(caught);

	caught = false;
	try {
		(void)generateRandomDag(5, 5, 10, 1, 1);
	} catch (const std::invalid_argument&) {
		caught = true;
	}
	CHECK(caught);

	std::cout << "\033[32m[OK]\033[0m Тест 02: Перехват всех исключений и граничные случаи\n";
}

void test03RuleOfFiveAndStaticAssertions() {
	static_assert(std::is_nothrow_move_constructible_v<DynamicArray<int>>, "DynamicArray move ctor must be noexcept");
	static_assert(std::is_nothrow_move_assignable_v<DynamicArray<int>>, "DynamicArray move assign must be noexcept");
	static_assert(std::is_nothrow_move_constructible_v<MinHeap<int>>, "MinHeap move ctor must be noexcept");
	static_assert(std::is_nothrow_move_assignable_v<MinHeap<int>>, "MinHeap move assign must be noexcept");
	static_assert(std::is_nothrow_move_constructible_v<AdjacencyList<int, int>>, "AdjacencyList move ctor must be noexcept");
	static_assert(std::is_nothrow_move_assignable_v<AdjacencyList<int, int>>, "AdjacencyList move assign must be noexcept");
	static_assert(std::is_nothrow_move_constructible_v<DirectedGraph<int, int>>, "DirectedGraph move ctor must be noexcept");
	static_assert(std::is_nothrow_move_assignable_v<DirectedGraph<int, int>>, "DirectedGraph move assign must be noexcept");
	static_assert(std::is_nothrow_move_constructible_v<ShortestPathResult<int, int>>, "ShortestPathResult move ctor must be noexcept");
	static_assert(std::is_nothrow_move_assignable_v<ShortestPathResult<int, int>>, "ShortestPathResult move assign must be noexcept");
	static_assert(std::is_nothrow_move_constructible_v<SccResult<int>>, "SccResult move ctor must be noexcept");
	static_assert(std::is_nothrow_move_assignable_v<SccResult<int>>, "SccResult move assign must be noexcept");
	static_assert(std::is_nothrow_move_constructible_v<TopologicalSortResult<int>>, "TopologicalSortResult move ctor must be noexcept");
	static_assert(std::is_nothrow_move_assignable_v<TopologicalSortResult<int>>, "TopologicalSortResult move assign must be noexcept");

	DynamicArray<int> a1;
	a1.pushBack(10);
	a1.pushBack(20);
	DynamicArray<int> aCopy(a1);
	CHECK(aCopy.size() == 2 && aCopy[1] == 20);
	DynamicArray<int>& aSelf = aCopy;
	aCopy = aSelf;
	CHECK(aCopy.size() == 2);
	DynamicArray<int> aMoved(std::move(aCopy));
	CHECK(aMoved.size() == 2 && aCopy.isEmpty());
	aCopy.pushBack(99);
	CHECK(aCopy.size() == 1 && aCopy[0] == 99);
	DynamicArray<int>& aMoveSelf = aMoved;
	aMoved = std::move(aMoveSelf);
	CHECK(aMoved.size() == 2);

	MinHeap<int> h1;
	h1.push(30);
	h1.push(10);
	h1.push(20);
	MinHeap<int> hCopy(h1);
	CHECK(hCopy.size() == 3 && hCopy.peek() == 10);
	MinHeap<int>& hSelf = hCopy;
	hCopy = hSelf;
	CHECK(hCopy.size() == 3 && hCopy.peek() == 10);
	MinHeap<int> hAssigned;
	hAssigned = h1;
	CHECK(hAssigned.size() == 3 && hAssigned.extractMin() == 10);
	CHECK(h1.size() == 3 && h1.peek() == 10);
	MinHeap<int> hMoved(std::move(h1));
	CHECK(hMoved.size() == 3 && h1.isEmpty());
	h1.push(5);
	CHECK(h1.size() == 1 && h1.peek() == 5);
	MinHeap<int>& hMoveSelf = hMoved;
	hMoved = std::move(hMoveSelf);
	CHECK(hMoved.size() == 3);
	MinHeap<int> hMoveAssign;
	hMoveAssign = std::move(hMoved);
	CHECK(hMoveAssign.size() == 3 && hMoved.isEmpty());

	DirectedGraph<int, int> g1;
	g1.addVertex(1);
	g1.addVertex(2);
	g1.addVertex(3);
	g1.addEdge(1, 2, 10);
	g1.addEdge(2, 3, 20);

	DirectedGraph<int, int> gCopy(g1);
	CHECK(gCopy.vertexCount() == 3);
	CHECK(gCopy.edgeCount() == 2);
	CHECK(gCopy.getEdgeWeight(1, 2) == 10);

	gCopy.addVertex(4);
	CHECK(!g1.hasVertex(4));

	DirectedGraph<int, int>& selfRef = gCopy;
	gCopy = selfRef;
	CHECK(gCopy.vertexCount() == 4);
	CHECK(gCopy.edgeCount() == 2);

	DirectedGraph<int, int> gAssigned;
	gAssigned = g1;
	CHECK(gAssigned.vertexCount() == 3);
	CHECK(gAssigned.getEdgeWeight(2, 3) == 20);

	DirectedGraph<int, int> gMoved(std::move(gAssigned));
	CHECK(gMoved.vertexCount() == 3);
	CHECK(gMoved.edgeCount() == 2);
	CHECK(gAssigned.isEmpty());
	CHECK(gAssigned.vertexCount() == 0);
	CHECK(gAssigned.edgeCount() == 0);
	CHECK(gAssigned.addVertex(100));
	CHECK(gAssigned.vertexCount() == 1);

	DirectedGraph<int, int>& selfMoveRef = gMoved;
	gMoved = std::move(selfMoveRef);
	CHECK(gMoved.vertexCount() == 3);

	DirectedGraph<int, int> gMoveAssign;
	gMoveAssign = std::move(gMoved);
	CHECK(gMoveAssign.vertexCount() == 3);
	CHECK(gMoved.isEmpty());

	std::cout << "\033[32m[OK]\033[0m Тест 03: Правило пяти, самоприсваивание и static_assert(noexcept) для всех классов\n";
}

void test04MinimalContractAndDomainTypes() {
	static_assert(!std::is_default_constructible_v<StrictKey>, "StrictKey must not be default constructible");
	static_assert(!std::is_convertible_v<int, StrictKey>, "StrictKey ctor must be explicit");
	static_assert(!std::is_copy_assignable_v<StrictKey>, "StrictKey must not be copy assignable");
	static_assert(!std::is_move_assignable_v<StrictKey>, "StrictKey must not be move assignable");
	static_assert(!std::is_default_constructible_v<Station>, "Station must not be default constructible");
	static_assert(!std::is_convertible_v<int, Station>, "Station must not be implicitly convertible from int");
	static_assert(std::is_constructible_v<Station, int, std::string>, "Station must be constructible from id and name");
	static_assert(!std::is_default_constructible_v<TravelTime>, "TravelTime must not be default constructible");
	static_assert(!std::is_convertible_v<int, TravelTime>, "TravelTime ctor must be explicit");

	DynamicArray<StrictKey> strictArrBox;
	strictArrBox.pushBack(StrictKey(10));
	strictArrBox.pushBack(StrictKey(30));
	strictArrBox.insertAt(1, StrictKey(20));
	CHECK(strictArrBox.size() == 3);
	CHECK(strictArrBox[0].get() == 10 && strictArrBox[1].get() == 20 && strictArrBox[2].get() == 30);
	strictArrBox.removeAt(1);
	CHECK(strictArrBox.size() == 2);
	CHECK(strictArrBox[0].get() == 10 && strictArrBox[1].get() == 30);

	DirectedGraph<StrictKey, TravelTime> strictGraph;
	StrictKey k1(1);
	StrictKey k2(2);
	StrictKey k3(3);
	CHECK(strictGraph.addVertex(k1));
	CHECK(strictGraph.addVertex(k2));
	CHECK(strictGraph.addVertex(k3));
	CHECK(strictGraph.addEdge(k1, k2, TravelTime(0, 25)));
	CHECK(strictGraph.addEdge(k2, k3, TravelTime(0, 40)));
	CHECK(strictGraph.addEdge(k1, k3, TravelTime(1, 30)));

	std::ostringstream ossStrict;
	strictGraph.print(ossStrict);
	CHECK(ossStrict.str().find("K1") != std::string::npos);
	CHECK(ossStrict.str().find("\033[") == std::string::npos);

	ShortestPathResult<StrictKey, TravelTime> strictHeap = dijkstraHeap(strictGraph, k1, TravelTime(0));
	ShortestPathResult<StrictKey, TravelTime> strictArr = dijkstraArray(strictGraph, k1, TravelTime(0));
	ShortestPathResult<StrictKey, TravelTime> strictBf = bellmanFord(strictGraph, k1, TravelTime(0));
	CHECK(strictHeap.isReachable(k3));
	CHECK(strictHeap.getDistance(k3).getTotalMinutes() == 65);
	CHECK(strictArr.getDistance(k3).getTotalMinutes() == 65);
	CHECK(strictBf.getDistance(k3).getTotalMinutes() == 65);
	CHECK(strictHeap.getPath(k3).size() == 3);

	SccResult<StrictKey> strictScc = findStronglyConnectedComponents(strictGraph);
	CHECK(strictScc.componentCount() == 3);

	TopologicalSortResult<StrictKey> strictTopo = topologicalSort(strictGraph);
	CHECK(strictTopo.isDAG());
	CHECK(strictTopo.order().size() == 3);

	DirectedGraph<StrictKey, TravelTime> strictCopy(strictGraph);
	CHECK(strictCopy.removeEdge(k1, k3));
	CHECK(strictCopy.edgeCount() == 2);
	CHECK(strictCopy.removeVertex(k2));
	CHECK(strictCopy.vertexCount() == 2 && strictCopy.edgeCount() == 0);
	DirectedGraph<StrictKey, TravelTime> strictMoved(std::move(strictCopy));
	CHECK(strictMoved.vertexCount() == 2 && strictCopy.isEmpty());

	std::ostringstream ossNegTime;
	ossNegTime << TravelTime(-75);
	CHECK(ossNegTime.str() == "-1ч 15м");

	std::ostringstream ossMinTime;
	ossMinTime << TravelTime(INT_MIN);
	CHECK(ossMinTime.str().find("-") == 0);

	DirectedGraph<Station, TravelTime> network;
	Station s1(10, "Киевская");
	Station s2(20, "Арбатская");
	Station s3(30, "Курская");
	network.addVertex(s1);
	network.addVertex(s2);
	network.addVertex(s3);
	network.addEdge(s1, s2, TravelTime(12));
	network.addEdge(s2, s3, TravelTime(18));
	network.addEdge(s1, s3, TravelTime(45));

	std::ostringstream ossGraph;
	network.print(ossGraph);
	std::string textGraph = ossGraph.str();
	CHECK(textGraph.find("\033[") == std::string::npos);
	CHECK(textGraph.find("Киевская") != std::string::npos);
	CHECK(textGraph.find("0ч 12м") != std::string::npos);

	ShortestPathResult<Station, TravelTime> route = dijkstraHeap(network, s1, TravelTime(0));
	CHECK(route.getDistance(s3).getTotalMinutes() == 30);

	std::ostringstream ossPath;
	route.print(ossPath);
	CHECK(ossPath.str().find("\033[") == std::string::npos);
	CHECK(ossPath.str().find("0ч 30м") != std::string::npos);

	std::cout << "\033[32m[OK]\033[0m Тест 04: Минимальный контракт на T (без operator= и ==), прикладные типы и вывод\n";
}

void test05ShortestPathsAlgorithms() {
	DirectedGraph<int, int> g;
	for (int i = 1; i <= 6; ++i) {
		g.addVertex(i);
	}
	g.addEdge(1, 2, 7);
	g.addEdge(1, 3, 9);
	g.addEdge(1, 6, 14);
	g.addEdge(2, 3, 10);
	g.addEdge(2, 4, 15);
	g.addEdge(3, 4, 11);
	g.addEdge(3, 6, 2);
	g.addEdge(4, 5, 6);
	g.addEdge(6, 5, 9);
	g.addVertex(7);

	ShortestPathResult<int, int> rHeap = dijkstraHeap(g, 1);
	ShortestPathResult<int, int> rArr = dijkstraArray(g, 1);
	ShortestPathResult<int, int> rBf = bellmanFord(g, 1);

	int expected[7] = {0, 7, 9, 20, 20, 11, -1};
	for (int v = 1; v <= 6; ++v) {
		CHECK(rHeap.isReachable(v));
		CHECK(rArr.isReachable(v));
		CHECK(rBf.isReachable(v));
		CHECK(rHeap.getDistance(v) == expected[v - 1]);
		CHECK(rArr.getDistance(v) == expected[v - 1]);
		CHECK(rBf.getDistance(v) == expected[v - 1]);
	}
	CHECK(!rHeap.isReachable(7));
	CHECK(!rArr.isReachable(7));
	CHECK(!rBf.isReachable(7));
	CHECK(rHeap.getPath(5).size() == 4);
	CHECK(rHeap.getPath(5)[0] == 1);
	CHECK(rHeap.getPath(5)[1] == 3);
	CHECK(rHeap.getPath(5)[2] == 6);
	CHECK(rHeap.getPath(5)[3] == 5);

	DirectedGraph<int, double> gNeg;
	gNeg.addVertex(1);
	gNeg.addVertex(2);
	gNeg.addVertex(3);
	gNeg.addVertex(4);
	gNeg.addVertex(5);
	gNeg.addEdge(1, 2, 4.5);
	gNeg.addEdge(1, 3, 2.0);
	gNeg.addEdge(2, 3, -3.5);
	gNeg.addEdge(4, 5, -2.0);
	gNeg.addEdge(5, 4, -2.0);

	ShortestPathResult<int, double> rNeg = bellmanFord(gNeg, 1, 0.0);
	CHECK(!rNeg.hasNegativeCycle());
	CHECK(rNeg.isReachable(3));
	CHECK(std::fabs(rNeg.getDistance(3) - 1.0) < 1e-9);
	CHECK(!rNeg.isReachable(4));

	ShortestPathResult<int, double> rNegCycle = bellmanFord(gNeg, 4, 0.0);
	CHECK(rNegCycle.hasNegativeCycle());

	DirectedGraph<int, int> singleNegLoop;
	singleNegLoop.addVertex(1);
	singleNegLoop.addEdge(1, 1, -3);
	ShortestPathResult<int, int> rSingleNeg = bellmanFord(singleNegLoop, 1);
	CHECK(rSingleNeg.hasNegativeCycle());
	std::ostringstream ossNegCycle;
	rSingleNeg.print(ossNegCycle);
	CHECK(ossNegCycle.str().find("\033[") == std::string::npos);

	std::cout << "\033[32m[OK]\033[0m Тест 05: Кратчайшие пути (Дейкстра куча/массив, Беллман-Форд, отрицательные веса)\n";
}

void test06StronglyConnectedComponents() {
	DirectedGraph<int, int> empty;
	SccResult<int> emptyRes = findStronglyConnectedComponents(empty);
	CHECK(emptyRes.componentCount() == 0);
	std::ostringstream ossEmptyScc;
	emptyRes.print(ossEmptyScc);
	CHECK(ossEmptyScc.str().find("\033[") == std::string::npos);

	DirectedGraph<int, int> g;
	for (int i = 1; i <= 8; ++i) {
		g.addVertex(i);
	}
	g.addEdge(1, 2, 1);
	g.addEdge(2, 3, 1);
	g.addEdge(3, 1, 1);
	g.addEdge(2, 4, 1);
	g.addEdge(4, 5, 1);
	g.addEdge(5, 4, 1);
	g.addEdge(5, 6, 1);
	g.addEdge(6, 7, 1);
	g.addEdge(7, 8, 1);
	g.addEdge(8, 6, 1);

	SccResult<int> res = findStronglyConnectedComponents(g);
	CHECK(res.componentCount() == 3);
	CHECK(res.sameComponent(1, 2));
	CHECK(res.sameComponent(2, 3));
	CHECK(!res.sameComponent(1, 4));
	CHECK(res.sameComponent(4, 5));
	CHECK(res.sameComponent(6, 8));
	CHECK(!res.sameComponent(5, 6));

	std::ostringstream oss;
	res.print(oss);
	CHECK(oss.str().find("\033[") == std::string::npos);

	std::cout << "\033[32m[OK]\033[0m Тест 06: Компоненты сильной связности (алгоритм Косарайю)\n";
}

void test07TopologicalSort() {
	DirectedGraph<int, int> empty;
	TopologicalSortResult<int> emptyRes = topologicalSort(empty);
	CHECK(emptyRes.isDAG());
	CHECK(emptyRes.order().isEmpty());
	std::ostringstream ossEmptyTopo;
	emptyRes.print(ossEmptyTopo);
	CHECK(ossEmptyTopo.str().find("\033[") == std::string::npos);

	DirectedGraph<int, int> selfLoop;
	selfLoop.addVertex(1);
	selfLoop.addEdge(1, 1, 1);
	TopologicalSortResult<int> loopRes = topologicalSort(selfLoop);
	CHECK(!loopRes.isDAG());

	DirectedGraph<int, int> dag;
	for (int i = 1; i <= 6; ++i) {
		dag.addVertex(i);
	}
	dag.addEdge(1, 2, 1);
	dag.addEdge(1, 3, 1);
	dag.addEdge(2, 4, 1);
	dag.addEdge(3, 4, 1);
	dag.addEdge(4, 5, 1);

	TopologicalSortResult<int> dagRes = topologicalSort(dag);
	CHECK(dagRes.isDAG());
	CHECK(dagRes.order().size() == 6);

	int pos[7] = {0, 0, 0, 0, 0, 0, 0};
	for (std::size_t i = 0; i < dagRes.order().size(); ++i) {
		pos[dagRes.order()[i]] = static_cast<int>(i);
	}
	dag.forEachEdge([&](const int& from, const int& to, const int&) {
		CHECK(pos[from] < pos[to]);
	});

	dag.addEdge(5, 2, 1);
	TopologicalSortResult<int> cyclicRes = topologicalSort(dag);
	CHECK(!cyclicRes.isDAG());
	CHECK(cyclicRes.order().isEmpty());

	std::ostringstream oss;
	cyclicRes.print(oss);
	CHECK(oss.str().find("\033[") == std::string::npos);

	std::cout << "\033[32m[OK]\033[0m Тест 07: Топологическое упорядочение (алгоритм Кана и детекция циклов)\n";
}

bool isReachableBfs(const DirectedGraph<int, int>& g, int start, int target) {
	if (start == target) {
		return true;
	}
	std::size_t n = g.vertexCount();
	DynamicArray<bool> visited(n, false);
	DynamicArray<int> queue;
	queue.reserve(n);
	visited[static_cast<std::size_t>(start)] = true;
	queue.pushBack(start);

	std::size_t head = 0;
	while (head < queue.size()) {
		int u = queue[head++];
		bool found = false;
		g.forEachOutgoingEdge(u, [&](const int& to, const int&) {
			if (to == target) {
				found = true;
			}
			std::size_t idx = static_cast<std::size_t>(to);
			if (!visited[idx]) {
				visited[idx] = true;
				queue.pushBack(to);
			}
		});
		if (found) {
			return true;
		}
	}
	return false;
}

void test08StressInvariants() {
	DirectedGraph<int, int> zeroGraph = generateRandomGraph(0, 10, 1, 10, 7);
	CHECK(zeroGraph.isEmpty() && zeroGraph.vertexCount() == 0 && zeroGraph.edgeCount() == 0);
	DirectedGraph<int, int> zeroDag = generateRandomDag(0, 10, 1, 10, 7);
	CHECK(zeroDag.isEmpty() && zeroDag.vertexCount() == 0 && zeroDag.edgeCount() == 0);
	DirectedGraph<int, int> noEdgeGraph = generateRandomGraph(4, 0, 1, 10, 7);
	CHECK(noEdgeGraph.vertexCount() == 4 && noEdgeGraph.edgeCount() == 0);
	DirectedGraph<int, int> clampedGraph = generateRandomGraph(5, 1000, 1, 10, 7);
	CHECK(clampedGraph.vertexCount() == 5 && clampedGraph.edgeCount() == 20);
	DirectedGraph<int, int> clampedDag = generateRandomDag(5, 1000, 1, 10, 7);
	CHECK(clampedDag.vertexCount() == 5 && clampedDag.edgeCount() == 10);
	CHECK(topologicalSort(clampedDag).isDAG());

	MinHeap<int> stressHeap;
	std::mt19937 heapRng(42);
	std::uniform_int_distribution<int> valDist(-1000, 1000);
	for (int i = 0; i < 300; ++i) {
		stressHeap.push(valDist(heapRng));
	}
	int prevVal = stressHeap.extractMin();
	while (!stressHeap.isEmpty()) {
		int curVal = stressHeap.extractMin();
		CHECK(prevVal <= curVal);
		prevVal = curVal;
	}

	for (unsigned int seed = 1; seed <= 12; ++seed) {
		std::size_t n = 25;
		std::size_t m = 80;
		DirectedGraph<int, int> g = generateRandomGraph(n, m, 0, 50, seed);

		ShortestPathResult<int, int> rHeap = dijkstraHeap(g, 0);
		ShortestPathResult<int, int> rArr = dijkstraArray(g, 0);
		ShortestPathResult<int, int> rBf = bellmanFord(g, 0);

		for (int v = 0; v < static_cast<int>(n); ++v) {
			CHECK(rHeap.isReachable(v) == rArr.isReachable(v));
			CHECK(rHeap.isReachable(v) == rBf.isReachable(v));
			if (rHeap.isReachable(v)) {
				int dist = rHeap.getDistance(v);
				CHECK(dist == rArr.getDistance(v));
				CHECK(dist == rBf.getDistance(v));

				auto verifyPath = [&](const DynamicArray<int>& p) {
					CHECK(!p.isEmpty());
					CHECK(p.front() == 0);
					CHECK(p.back() == v);
					int sum = 0;
					for (std::size_t i = 0; i + 1 < p.size(); ++i) {
						CHECK(g.hasEdge(p[i], p[i + 1]));
						sum += g.getEdgeWeight(p[i], p[i + 1]);
					}
					CHECK(sum == dist);
				};
				verifyPath(rHeap.getPath(v));
				verifyPath(rArr.getPath(v));
				verifyPath(rBf.getPath(v));
			}
		}

		g.forEachEdge([&](const int& u, const int& v, const int& w) {
			if (rHeap.isReachable(u)) {
				CHECK(rHeap.isReachable(v));
				CHECK(rHeap.getDistance(v) <= rHeap.getDistance(u) + w);
			}
		});

		SccResult<int> scc = findStronglyConnectedComponents(g);
		DynamicArray<int> seen(n, 0);
		for (std::size_t c = 0; c < scc.componentCount(); ++c) {
			const DynamicArray<int>& comp = scc.getComponent(c);
			CHECK(!comp.isEmpty());
			int rep = comp[0];
			for (std::size_t i = 0; i < comp.size(); ++i) {
				int v = comp[i];
				seen[static_cast<std::size_t>(v)] += 1;
				CHECK(isReachableBfs(g, rep, v));
				CHECK(isReachableBfs(g, v, rep));
			}
		}
		for (std::size_t i = 0; i < n; ++i) {
			CHECK(seen[i] == 1);
		}
		for (std::size_t c1 = 0; c1 < scc.componentCount(); ++c1) {
			for (std::size_t c2 = c1 + 1; c2 < scc.componentCount(); ++c2) {
				int a = scc.getComponent(c1)[0];
				int b = scc.getComponent(c2)[0];
				CHECK(!(isReachableBfs(g, a, b) && isReachableBfs(g, b, a)));
			}
		}

		DirectedGraph<int, int> dag = generateRandomDag(n, 70, 1, 20, seed + 100);
		TopologicalSortResult<int> topo = topologicalSort(dag);
		CHECK(topo.isDAG());
		CHECK(topo.order().size() == n);
		DynamicArray<std::size_t> pos(n, 0);
		DynamicArray<int> counts(n, 0);
		for (std::size_t i = 0; i < topo.order().size(); ++i) {
			std::size_t v = static_cast<std::size_t>(topo.order()[i]);
			pos[v] = i;
			counts[v] += 1;
		}
		for (std::size_t i = 0; i < n; ++i) {
			CHECK(counts[i] == 1);
		}
		dag.forEachEdge([&](const int& u, const int& v, const int&) {
			CHECK(pos[static_cast<std::size_t>(u)] < pos[static_cast<std::size_t>(v)]);
		});
	}

	std::cout << "\033[32m[OK]\033[0m Тест 08: Стресс-тест инвариантов (куча, кратчайшие пути, КСС и топологический порядок)\n";
}

void test09MemoryTrackerAndExceptionSafety() {
	MemoryTracker::activeCount = 0;
	MemoryTracker::resetCounters(-1);

	{
		DynamicArray<MemoryTracker> arr;
		for (int i = 0; i < 8; ++i) {
			arr.pushBack(MemoryTracker(i));
		}
		int beforeFail = MemoryTracker::activeCount;
		CHECK(beforeFail == 8);

		MemoryTracker::resetCounters(5);
		bool caught = false;
		try {
			DynamicArray<MemoryTracker> copyArr(arr);
			(void)copyArr;
		} catch (const std::runtime_error&) {
			caught = true;
		}
		CHECK(caught);
		CHECK(MemoryTracker::activeCount == beforeFail);
		CHECK(arr.size() == 8 && arr[0].getId() == 0 && arr[7].getId() == 7);

		DynamicArray<MemoryTracker> targetArr;
		MemoryTracker::resetCounters(-1);
		targetArr.pushBack(MemoryTracker(42));
		int aliveArrPair = MemoryTracker::activeCount;
		CHECK(aliveArrPair == 9);
		MemoryTracker::resetCounters(4);
		caught = false;
		try {
			targetArr = arr;
		} catch (const std::runtime_error&) {
			caught = true;
		}
		CHECK(caught);
		CHECK(MemoryTracker::activeCount == aliveArrPair);
		CHECK(targetArr.size() == 1 && targetArr[0].getId() == 42);
		targetArr.clear();
		CHECK(MemoryTracker::activeCount == beforeFail);

		MemoryTracker::resetCounters(1);
		caught = false;
		try {
			MemoryTracker extra(99);
			arr.pushBack(extra);
		} catch (const std::runtime_error&) {
			caught = true;
		}
		CHECK(caught);
		CHECK(MemoryTracker::activeCount == beforeFail);
		CHECK(arr.size() == 8);

		MemoryTracker::resetCounters(1);
		caught = false;
		try {
			MemoryTracker mid(55);
			arr.insertAt(3, mid);
		} catch (const std::runtime_error&) {
			caught = true;
		}
		CHECK(caught);
		CHECK(MemoryTracker::activeCount == beforeFail);
		CHECK(arr.size() == 8);
	}
	MemoryTracker::resetCounters(-1);
	CHECK(MemoryTracker::activeCount == 0);

	{
		MinHeap<MemoryTracker> heap;
		for (int i = 10; i >= 1; --i) {
			heap.push(MemoryTracker(i));
		}
		int aliveHeap = MemoryTracker::activeCount;
		CHECK(aliveHeap == 10);

		MemoryTracker::resetCounters(4);
		bool caught = false;
		try {
			MinHeap<MemoryTracker> copyHeap(heap);
			(void)copyHeap;
		} catch (const std::runtime_error&) {
			caught = true;
		}
		CHECK(caught);
		CHECK(MemoryTracker::activeCount == aliveHeap);
		CHECK(heap.size() == 10 && heap.peek().getId() == 1);

		MinHeap<MemoryTracker> targetHeap;
		MemoryTracker::resetCounters(-1);
		targetHeap.push(MemoryTracker(77));
		int aliveBothHeaps = MemoryTracker::activeCount;
		CHECK(aliveBothHeaps == 11);

		MemoryTracker::resetCounters(3);
		caught = false;
		try {
			targetHeap = heap;
		} catch (const std::runtime_error&) {
			caught = true;
		}
		CHECK(caught);
		CHECK(MemoryTracker::activeCount == aliveBothHeaps);
		CHECK(targetHeap.size() == 1 && targetHeap.peek().getId() == 77);

		MemoryTracker::resetCounters(1);
		caught = false;
		try {
			MemoryTracker extraHeapItem(0);
			heap.push(extraHeapItem);
		} catch (const std::runtime_error&) {
			caught = true;
		}
		CHECK(caught);
		CHECK(MemoryTracker::activeCount == aliveBothHeaps);
		CHECK(heap.size() == 10 && heap.peek().getId() == 1);

		MemoryTracker::resetCounters(-1);
		while (!heap.isEmpty()) {
			(void)heap.extractMin();
		}
	}
	MemoryTracker::resetCounters(-1);
	CHECK(MemoryTracker::activeCount == 0);

	{
		AdjacencyList<MemoryTracker, MemoryTracker> storage;
		for (int i = 0; i < 5; ++i) {
			storage.addVertex(MemoryTracker(i));
		}
		storage.addEdge(MemoryTracker(0), MemoryTracker(1), MemoryTracker(10));
		storage.addEdge(MemoryTracker(1), MemoryTracker(2), MemoryTracker(20));
		int aliveStorage = MemoryTracker::activeCount;
		CHECK(aliveStorage == 7);

		MemoryTracker::resetCounters(4);
		bool caught = false;
		try {
			AdjacencyList<MemoryTracker, MemoryTracker> copyStorage(storage);
			(void)copyStorage;
		} catch (const std::runtime_error&) {
			caught = true;
		}
		CHECK(caught);
		CHECK(MemoryTracker::activeCount == aliveStorage);
		CHECK(storage.vertexCount() == 5 && storage.edgeCount() == 2);

		AdjacencyList<MemoryTracker, MemoryTracker> targetStorage;
		MemoryTracker::resetCounters(-1);
		targetStorage.addVertex(MemoryTracker(88));
		int aliveStoragePair = MemoryTracker::activeCount;
		CHECK(aliveStoragePair == 8);
		MemoryTracker::resetCounters(3);
		caught = false;
		try {
			targetStorage = storage;
		} catch (const std::runtime_error&) {
			caught = true;
		}
		CHECK(caught);
		CHECK(MemoryTracker::activeCount == aliveStoragePair);
		CHECK(targetStorage.vertexCount() == 1 && targetStorage.hasVertex(MemoryTracker(88)));
		targetStorage.clear();
		CHECK(MemoryTracker::activeCount == aliveStorage);

		MemoryTracker::resetCounters(3);
		caught = false;
		try {
			storage.removeVertex(MemoryTracker(2));
		} catch (const std::runtime_error&) {
			caught = true;
		}
		CHECK(caught);
		CHECK(MemoryTracker::activeCount == aliveStorage);
		CHECK(storage.vertexCount() == 5 && storage.edgeCount() == 2);

		MemoryTracker::resetCounters(1);
		caught = false;
		try {
			MemoryTracker newWeight(500);
			storage.updateEdgeWeight(MemoryTracker(0), MemoryTracker(1), newWeight);
		} catch (const std::runtime_error&) {
			caught = true;
		}
		CHECK(caught);
		CHECK(MemoryTracker::activeCount == aliveStorage);
		CHECK(storage.getEdgeWeight(MemoryTracker(0), MemoryTracker(1)).getId() == 10);
	}
	MemoryTracker::resetCounters(-1);
	CHECK(MemoryTracker::activeCount == 0);

	{
		DirectedGraph<MemoryTracker, MemoryTracker> g;
		for (int i = 0; i < 6; ++i) {
			g.addVertex(MemoryTracker(i));
		}
		g.addEdge(MemoryTracker(0), MemoryTracker(1), MemoryTracker(5));
		g.addEdge(MemoryTracker(1), MemoryTracker(2), MemoryTracker(7));
		g.addEdge(MemoryTracker(2), MemoryTracker(3), MemoryTracker(9));

		int aliveBefore = MemoryTracker::activeCount;
		CHECK(aliveBefore == 9);

		MemoryTracker::resetCounters(4);
		bool caught = false;
		try {
			DirectedGraph<MemoryTracker, MemoryTracker> gCopy(g);
			(void)gCopy;
		} catch (const std::runtime_error&) {
			caught = true;
		}
		CHECK(caught);
		CHECK(MemoryTracker::activeCount == aliveBefore);
		CHECK(g.vertexCount() == 6 && g.edgeCount() == 3);

		DirectedGraph<MemoryTracker, MemoryTracker> target;
		MemoryTracker::resetCounters(-1);
		target.addVertex(MemoryTracker(99));
		int aliveWithTarget = MemoryTracker::activeCount;
		CHECK(aliveWithTarget == 10);

		MemoryTracker::resetCounters(3);
		caught = false;
		try {
			target = g;
		} catch (const std::runtime_error&) {
			caught = true;
		}
		CHECK(caught);
		CHECK(MemoryTracker::activeCount == aliveWithTarget);
		CHECK(target.vertexCount() == 1);
		CHECK(target.hasVertex(MemoryTracker(99)));

		MemoryTracker::resetCounters(1);
		caught = false;
		try {
			MemoryTracker newV(50);
			g.addVertex(newV);
		} catch (const std::runtime_error&) {
			caught = true;
		}
		CHECK(caught);
		CHECK(MemoryTracker::activeCount == aliveWithTarget);
		CHECK(g.vertexCount() == 6 && !g.hasVertex(MemoryTracker(50)));

		MemoryTracker::resetCounters(1);
		caught = false;
		try {
			MemoryTracker newW(777);
			g.addEdge(MemoryTracker(0), MemoryTracker(5), newW);
		} catch (const std::runtime_error&) {
			caught = true;
		}
		CHECK(caught);
		CHECK(MemoryTracker::activeCount == aliveWithTarget);
		CHECK(g.edgeCount() == 3 && !g.hasEdge(MemoryTracker(0), MemoryTracker(5)));
	}
	MemoryTracker::resetCounters(-1);
	CHECK(MemoryTracker::activeCount == 0);

	std::cout << "\033[32m[OK]\033[0m Тест 09: MemoryTracker, 0 утечек и строгая гарантия при исключениях для всех владельцев\n";
}

}

void runAllTests() {
	std::cout << "\033[36m=== Запуск автоматических тестов ===\033[0m\n";
	test01EmptyAndBasicGraphOperations();
	test02ExceptionsAndBoundaryCases();
	test03RuleOfFiveAndStaticAssertions();
	test04MinimalContractAndDomainTypes();
	test05ShortestPathsAlgorithms();
	test06StronglyConnectedComponents();
	test07TopologicalSort();
	test08StressInvariants();
	test09MemoryTrackerAndExceptionSafety();
	std::cout << "\033[32mВсе 9 блоков тестов успешно пройдены!\033[0m\n";
}
