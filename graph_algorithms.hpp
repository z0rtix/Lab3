#ifndef GRAPH_ALGORITHMS_HPP
#define GRAPH_ALGORITHMS_HPP

#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <utility>

#include "directed_graph.hpp"
#include "dynamic_array.hpp"
#include "min_heap.hpp"

namespace detail {

struct ResultFactory;

template <typename TVertex>
bool verticesEqual(const TVertex& a, const TVertex& b) {
	return !(a < b) && !(b < a);
}

template <typename TVertex>
void mergeSortPointersRange(
	DynamicArray<const TVertex*>& arr,
	DynamicArray<const TVertex*>& buffer,
	std::size_t left,
	std::size_t right
) {
	if (right - left <= 1) {
		return;
	}
	std::size_t mid = left + (right - left) / 2;
	mergeSortPointersRange(arr, buffer, left, mid);
	mergeSortPointersRange(arr, buffer, mid, right);

	std::size_t i = left;
	std::size_t j = mid;
	std::size_t k = left;
	while (i < mid && j < right) {
		if (*arr[j] < *arr[i]) {
			buffer[k++] = arr[j++];
		} else {
			buffer[k++] = arr[i++];
		}
	}
	while (i < mid) {
		buffer[k++] = arr[i++];
	}
	while (j < right) {
		buffer[k++] = arr[j++];
	}
	for (std::size_t pos = left; pos < right; ++pos) {
		arr[pos] = buffer[pos];
	}
}

template <typename TVertex>
void sortVertexPointers(DynamicArray<const TVertex*>& arr) {
	if (arr.size() <= 1) {
		return;
	}
	DynamicArray<const TVertex*> buffer(arr.size(), nullptr);
	mergeSortPointersRange(arr, buffer, 0, arr.size());
}

template <typename TVertex>
bool binarySearchVertex(
	const DynamicArray<const TVertex*>& sortedVertices,
	const TVertex& target,
	std::size_t& outIndex
) {
	std::size_t left = 0;
	std::size_t right = sortedVertices.size();
	while (left < right) {
		std::size_t mid = left + (right - left) / 2;
		if (*sortedVertices[mid] < target) {
			left = mid + 1;
		} else {
			right = mid;
		}
	}
	if (left < sortedVertices.size() && verticesEqual(*sortedVertices[left], target)) {
		outIndex = left;
		return true;
	}
	return false;
}

template <typename TVertex, typename TWeight>
struct IndexedGraph {
	struct EdgeRef {
		std::size_t to;
		const TWeight* weight;

		EdgeRef(std::size_t target, const TWeight* w) noexcept : to(target), weight(w) {}
	};

	DynamicArray<const TVertex*> vertices;
	DynamicArray<DynamicArray<EdgeRef>> adj;

	explicit IndexedGraph(const DirectedGraph<TVertex, TWeight>& graph) {
		std::size_t count = graph.vertexCount();
		vertices.reserve(count);
		graph.forEachVertex([&](const TVertex& v) {
			vertices.pushBack(&v);
		});
		sortVertexPointers(vertices);

		adj.reserve(count);
		for (std::size_t i = 0; i < count; ++i) {
			adj.pushBack(DynamicArray<EdgeRef>());
		}

		for (std::size_t i = 0; i < count; ++i) {
			graph.forEachOutgoingEdge(*vertices[i], [&](const TVertex& to, const TWeight& weight) {
				std::size_t toIdx = 0;
				if (binarySearchVertex(vertices, to, toIdx)) {
					adj[i].pushBack(EdgeRef(toIdx, &weight));
				}
			});
		}
	}

	bool findIndex(const TVertex& target, std::size_t& outIndex) const {
		return binarySearchVertex(vertices, target, outIndex);
	}
};

template <typename TWeight>
struct HeapNode {
	TWeight distance;
	std::size_t vertexIndex;

	HeapNode(const TWeight& d, std::size_t idx) : distance(d), vertexIndex(idx) {}
	HeapNode(TWeight&& d, std::size_t idx) : distance(std::move(d)), vertexIndex(idx) {}

	bool operator<(const HeapNode& other) const {
		if (distance < other.distance) {
			return true;
		}
		if (other.distance < distance) {
			return false;
		}
		return vertexIndex < other.vertexIndex;
	}
};

}

template <typename TVertex, typename TWeight>
class ShortestPathResult {
	private:
		struct Entry {
			TVertex vertex;
			bool reachable;
			TWeight distance;
			bool hasParent;
			std::size_t parentIndex;

			Entry(
				const TVertex& v,
				bool isReachable,
				const TWeight& dist,
				bool parentExists,
				std::size_t parentIdx
			) : vertex(v),
				reachable(isReachable),
				distance(dist),
				hasParent(parentExists),
				parentIndex(parentIdx) {}
		};

		TVertex source;
		std::size_t sourceIdx;
		bool negativeCycleFlag;
		DynamicArray<Entry> entries;

		friend struct detail::ResultFactory;

		ShortestPathResult(
			const TVertex& src,
			std::size_t srcIndex,
			bool hasNegCycle,
			DynamicArray<Entry>&& resultEntries
		) : source(src),
			sourceIdx(srcIndex),
			negativeCycleFlag(hasNegCycle),
			entries(std::move(resultEntries)) {}

		bool findEntryIndex(const TVertex& target, std::size_t& outIndex) const {
			std::size_t left = 0;
			std::size_t right = entries.size();
			while (left < right) {
				std::size_t mid = left + (right - left) / 2;
				if (entries[mid].vertex < target) {
					left = mid + 1;
				} else {
					right = mid;
				}
			}
			if (left < entries.size() && detail::verticesEqual(entries[left].vertex, target)) {
				outIndex = left;
				return true;
			}
			return false;
		}

		DynamicArray<TVertex> buildPathByIndex(std::size_t targetIdx) const {
			DynamicArray<TVertex> path;
			if (!entries[targetIdx].reachable) {
				return path;
			}
			DynamicArray<std::size_t> reversed;
			std::size_t current = targetIdx;
			std::size_t guard = 0;
			while (guard <= entries.size()) {
				reversed.pushBack(current);
				if (current == sourceIdx || !entries[current].hasParent) {
					break;
				}
				current = entries[current].parentIndex;
				++guard;
			}
			path.reserve(reversed.size());
			for (std::size_t j = reversed.size(); j > 0; --j) {
				path.pushBack(entries[reversed[j - 1]].vertex);
			}
			return path;
		}

	public:
		const TVertex& sourceVertex() const noexcept {
			return source;
		}

		bool hasNegativeCycle() const noexcept {
			return negativeCycleFlag;
		}

		std::size_t vertexCount() const noexcept {
			return entries.size();
		}

		bool isReachable(const TVertex& target) const {
			if (negativeCycleFlag) {
				return false;
			}
			std::size_t idx = 0;
			if (!findEntryIndex(target, idx)) {
				return false;
			}
			return entries[idx].reachable;
		}

		const TWeight& getDistance(const TVertex& target) const {
			if (negativeCycleFlag) {
				throw std::logic_error("ShortestPathResult::getDistance: negative cycle detected");
			}
			std::size_t idx = 0;
			if (!findEntryIndex(target, idx) || !entries[idx].reachable) {
				throw std::out_of_range("ShortestPathResult::getDistance: vertex unreachable or missing");
			}
			return entries[idx].distance;
		}

		DynamicArray<TVertex> getPath(const TVertex& target) const {
			if (negativeCycleFlag) {
				throw std::logic_error("ShortestPathResult::getPath: negative cycle detected");
			}
			std::size_t idx = 0;
			if (!findEntryIndex(target, idx)) {
				throw std::out_of_range("ShortestPathResult::getPath: vertex not found");
			}
			return buildPathByIndex(idx);
		}

		void print(std::ostream& os = std::cout) const {
			bool useColor = (&os == &std::cout);
			const char* cyan = useColor ? "\033[36m" : "";
			const char* green = useColor ? "\033[32m" : "";
			const char* red = useColor ? "\033[31m" : "";
			const char* yellow = useColor ? "\033[33m" : "";
			const char* reset = useColor ? "\033[0m" : "";

			os << cyan << "Кратчайшие пути от вершины " << reset
				<< green << source << reset << ":\n";

			if (negativeCycleFlag) {
				os << red << "  Обнаружен достижимый цикл отрицательного веса. Кратчайшие пути не определены."
					<< reset << "\n";
				return;
			}

			for (std::size_t i = 0; i < entries.size(); ++i) {
				const Entry& entry = entries[i];
				os << "  до " << entry.vertex << ": ";
				if (!entry.reachable) {
					os << yellow << "недостижима" << reset << "\n";
					continue;
				}
				os << green << entry.distance << reset << " | путь: ";
				DynamicArray<TVertex> path = buildPathByIndex(i);
				for (std::size_t j = 0; j < path.size(); ++j) {
					if (j > 0) {
						os << " -> ";
					}
					os << path[j];
				}
				os << "\n";
			}
		}
};

template <typename TVertex>
class SccResult {
	private:
		DynamicArray<DynamicArray<TVertex>> components;

		friend struct detail::ResultFactory;

		explicit SccResult(DynamicArray<DynamicArray<TVertex>>&& comps)
			: components(std::move(comps)) {}

	public:
		std::size_t componentCount() const noexcept {
			return components.size();
		}

		const DynamicArray<TVertex>& getComponent(std::size_t index) const {
			return components.at(index);
		}

		bool sameComponent(const TVertex& a, const TVertex& b) const {
			for (std::size_t i = 0; i < components.size(); ++i) {
				bool foundA = false;
				bool foundB = false;
				for (std::size_t j = 0; j < components[i].size(); ++j) {
					if (detail::verticesEqual(components[i][j], a)) {
						foundA = true;
					}
					if (detail::verticesEqual(components[i][j], b)) {
						foundB = true;
					}
				}
				if (foundA && foundB) {
					return true;
				}
				if (foundA || foundB) {
					return false;
				}
			}
			return false;
		}

		void print(std::ostream& os = std::cout) const {
			bool useColor = (&os == &std::cout);
			const char* cyan = useColor ? "\033[36m" : "";
			const char* green = useColor ? "\033[32m" : "";
			const char* yellow = useColor ? "\033[33m" : "";
			const char* reset = useColor ? "\033[0m" : "";

			os << cyan << "Компоненты сильной связности" << reset
				<< " (всего: " << green << components.size() << reset << "):\n";
			if (components.isEmpty()) {
				os << yellow << "  (граф пуст)" << reset << "\n";
				return;
			}
			for (std::size_t i = 0; i < components.size(); ++i) {
				os << "  КСС #" << (i + 1) << ": { ";
				for (std::size_t j = 0; j < components[i].size(); ++j) {
					if (j > 0) {
						os << ", ";
					}
					os << green << components[i][j] << reset;
				}
				os << " }\n";
			}
		}
};

template <typename TVertex>
class TopologicalSortResult {
	private:
		bool acyclicFlag;
		DynamicArray<TVertex> sortedVertices;

		friend struct detail::ResultFactory;

		TopologicalSortResult(bool isAcyclic, DynamicArray<TVertex>&& order)
			: acyclicFlag(isAcyclic), sortedVertices(std::move(order)) {}

	public:
		bool isDAG() const noexcept {
			return acyclicFlag;
		}

		const DynamicArray<TVertex>& order() const noexcept {
			return sortedVertices;
		}

		void print(std::ostream& os = std::cout) const {
			bool useColor = (&os == &std::cout);
			const char* cyan = useColor ? "\033[36m" : "";
			const char* green = useColor ? "\033[32m" : "";
			const char* red = useColor ? "\033[31m" : "";
			const char* yellow = useColor ? "\033[33m" : "";
			const char* reset = useColor ? "\033[0m" : "";

			os << cyan << "Топологическое упорядочение" << reset << ":\n";
			if (!acyclicFlag) {
				os << red << "  Граф содержит цикл. Топологический порядок не существует."
					<< reset << "\n";
				return;
			}
			if (sortedVertices.isEmpty()) {
				os << yellow << "  (граф пуст)" << reset << "\n";
				return;
			}
			os << "  ";
			for (std::size_t i = 0; i < sortedVertices.size(); ++i) {
				if (i > 0) {
					os << " -> ";
				}
				os << green << sortedVertices[i] << reset;
			}
			os << "\n";
		}
};

namespace detail {

struct ResultFactory {
	template <typename TVertex, typename TWeight>
	static ShortestPathResult<TVertex, TWeight> buildShortestPath(
		const IndexedGraph<TVertex, TWeight>& indexed,
		std::size_t sourceIdx,
		const DynamicArray<bool>& hasDist,
		const DynamicArray<TWeight>& dist,
		const DynamicArray<bool>& hasParent,
		const DynamicArray<std::size_t>& parent,
		const TWeight& zeroWeight
	) {
		using Entry = typename ShortestPathResult<TVertex, TWeight>::Entry;
		std::size_t n = indexed.vertices.size();
		DynamicArray<Entry> entries;
		entries.reserve(n);

		for (std::size_t i = 0; i < n; ++i) {
			entries.pushBack(
				Entry(
					*indexed.vertices[i],
					hasDist[i],
					hasDist[i] ? dist[i] : zeroWeight,
					hasDist[i] ? hasParent[i] : false,
					hasDist[i] ? parent[i] : 0
				)
			);
		}

		return ShortestPathResult<TVertex, TWeight>(
			*indexed.vertices[sourceIdx],
			sourceIdx,
			false,
			std::move(entries)
		);
	}

	template <typename TVertex, typename TWeight>
	static ShortestPathResult<TVertex, TWeight> buildNegativeCycle(
		const IndexedGraph<TVertex, TWeight>& indexed,
		std::size_t sourceIdx,
		const TWeight& zeroWeight
	) {
		using Entry = typename ShortestPathResult<TVertex, TWeight>::Entry;
		std::size_t n = indexed.vertices.size();
		DynamicArray<Entry> entries;
		entries.reserve(n);

		for (std::size_t i = 0; i < n; ++i) {
			entries.pushBack(Entry(*indexed.vertices[i], false, zeroWeight, false, 0));
		}

		return ShortestPathResult<TVertex, TWeight>(
			*indexed.vertices[sourceIdx],
			sourceIdx,
			true,
			std::move(entries)
		);
	}

	template <typename TVertex>
	static SccResult<TVertex> buildScc(DynamicArray<DynamicArray<TVertex>>&& comps) {
		return SccResult<TVertex>(std::move(comps));
	}

	template <typename TVertex>
	static TopologicalSortResult<TVertex> buildTopo(bool isAcyclic, DynamicArray<TVertex>&& order) {
		return TopologicalSortResult<TVertex>(isAcyclic, std::move(order));
	}
};

template <typename TVertex, typename TWeight>
void validateNonNegativeWeights(
	const IndexedGraph<TVertex, TWeight>& indexed,
	const TWeight& zeroWeight
) {
	for (std::size_t u = 0; u < indexed.adj.size(); ++u) {
		for (std::size_t i = 0; i < indexed.adj[u].size(); ++i) {
			if (*indexed.adj[u][i].weight < zeroWeight) {
				throw std::invalid_argument("Dijkstra requires non-negative edge weights");
			}
		}
	}
}

}

template <typename TVertex, typename TWeight>
ShortestPathResult<TVertex, TWeight> dijkstraHeap(
	const DirectedGraph<TVertex, TWeight>& graph,
	const TVertex& source,
	const TWeight& zeroWeight = TWeight()
) {
	detail::IndexedGraph<TVertex, TWeight> indexed(graph);
	std::size_t sourceIdx = 0;
	if (!indexed.findIndex(source, sourceIdx)) {
		throw std::out_of_range("dijkstraHeap: source vertex not found");
	}
	detail::validateNonNegativeWeights(indexed, zeroWeight);

	std::size_t n = indexed.vertices.size();
	DynamicArray<bool> hasDist(n, false);
	DynamicArray<bool> visited(n, false);
	DynamicArray<TWeight> dist(n, zeroWeight);
	DynamicArray<bool> hasParent(n, false);
	DynamicArray<std::size_t> parent(n, 0);

	hasDist[sourceIdx] = true;
	MinHeap<detail::HeapNode<TWeight>> heap;
	heap.push(detail::HeapNode<TWeight>(zeroWeight, sourceIdx));

	while (!heap.isEmpty()) {
		detail::HeapNode<TWeight> top = heap.extractMin();
		std::size_t u = top.vertexIndex;
		if (visited[u]) {
			continue;
		}
		visited[u] = true;

		const auto& edges = indexed.adj[u];
		for (std::size_t i = 0; i < edges.size(); ++i) {
			std::size_t v = edges[i].to;
			if (visited[v]) {
				continue;
			}
			TWeight candidate = dist[u] + *edges[i].weight;
			if (!hasDist[v] || candidate < dist[v]) {
				hasDist[v] = true;
				dist[v] = candidate;
				hasParent[v] = true;
				parent[v] = u;
				heap.push(detail::HeapNode<TWeight>(candidate, v));
			}
		}
	}

	return detail::ResultFactory::buildShortestPath(
		indexed,
		sourceIdx,
		hasDist,
		dist,
		hasParent,
		parent,
		zeroWeight
	);
}

template <typename TVertex, typename TWeight>
ShortestPathResult<TVertex, TWeight> dijkstraArray(
	const DirectedGraph<TVertex, TWeight>& graph,
	const TVertex& source,
	const TWeight& zeroWeight = TWeight()
) {
	detail::IndexedGraph<TVertex, TWeight> indexed(graph);
	std::size_t sourceIdx = 0;
	if (!indexed.findIndex(source, sourceIdx)) {
		throw std::out_of_range("dijkstraArray: source vertex not found");
	}
	detail::validateNonNegativeWeights(indexed, zeroWeight);

	std::size_t n = indexed.vertices.size();
	DynamicArray<bool> hasDist(n, false);
	DynamicArray<bool> visited(n, false);
	DynamicArray<TWeight> dist(n, zeroWeight);
	DynamicArray<bool> hasParent(n, false);
	DynamicArray<std::size_t> parent(n, 0);

	hasDist[sourceIdx] = true;

	for (std::size_t step = 0; step < n; ++step) {
		bool found = false;
		std::size_t u = 0;
		for (std::size_t i = 0; i < n; ++i) {
			if (!visited[i] && hasDist[i]) {
				if (!found || dist[i] < dist[u]) {
					found = true;
					u = i;
				}
			}
		}
		if (!found) {
			break;
		}
		visited[u] = true;

		const auto& edges = indexed.adj[u];
		for (std::size_t i = 0; i < edges.size(); ++i) {
			std::size_t v = edges[i].to;
			if (visited[v]) {
				continue;
			}
			TWeight candidate = dist[u] + *edges[i].weight;
			if (!hasDist[v] || candidate < dist[v]) {
				hasDist[v] = true;
				dist[v] = candidate;
				hasParent[v] = true;
				parent[v] = u;
			}
		}
	}

	return detail::ResultFactory::buildShortestPath(
		indexed,
		sourceIdx,
		hasDist,
		dist,
		hasParent,
		parent,
		zeroWeight
	);
}

template <typename TVertex, typename TWeight>
ShortestPathResult<TVertex, TWeight> bellmanFord(
	const DirectedGraph<TVertex, TWeight>& graph,
	const TVertex& source,
	const TWeight& zeroWeight = TWeight()
) {
	detail::IndexedGraph<TVertex, TWeight> indexed(graph);
	std::size_t sourceIdx = 0;
	if (!indexed.findIndex(source, sourceIdx)) {
		throw std::out_of_range("bellmanFord: source vertex not found");
	}

	std::size_t n = indexed.vertices.size();
	DynamicArray<bool> hasDist(n, false);
	DynamicArray<TWeight> dist(n, zeroWeight);
	DynamicArray<bool> hasParent(n, false);
	DynamicArray<std::size_t> parent(n, 0);

	hasDist[sourceIdx] = true;

	for (std::size_t iter = 0; iter + 1 < n; ++iter) {
		bool updated = false;
		for (std::size_t u = 0; u < n; ++u) {
			if (!hasDist[u]) {
				continue;
			}
			const auto& edges = indexed.adj[u];
			for (std::size_t i = 0; i < edges.size(); ++i) {
				std::size_t v = edges[i].to;
				TWeight candidate = dist[u] + *edges[i].weight;
				if (!hasDist[v] || candidate < dist[v]) {
					hasDist[v] = true;
					dist[v] = candidate;
					hasParent[v] = true;
					parent[v] = u;
					updated = true;
				}
			}
		}
		if (!updated) {
			break;
		}
	}

	bool hasNegCycle = false;
	for (std::size_t u = 0; u < n && !hasNegCycle; ++u) {
		if (!hasDist[u]) {
			continue;
		}
		const auto& edges = indexed.adj[u];
		for (std::size_t i = 0; i < edges.size(); ++i) {
			std::size_t v = edges[i].to;
			TWeight candidate = dist[u] + *edges[i].weight;
			if (!hasDist[v] || candidate < dist[v]) {
				hasNegCycle = true;
				break;
			}
		}
	}

	if (hasNegCycle) {
		return detail::ResultFactory::buildNegativeCycle(indexed, sourceIdx, zeroWeight);
	}

	return detail::ResultFactory::buildShortestPath(
		indexed,
		sourceIdx,
		hasDist,
		dist,
		hasParent,
		parent,
		zeroWeight
	);
}

template <typename TVertex, typename TWeight>
SccResult<TVertex> findStronglyConnectedComponents(
	const DirectedGraph<TVertex, TWeight>& graph
) {
	detail::IndexedGraph<TVertex, TWeight> indexed(graph);
	std::size_t n = indexed.vertices.size();

	DynamicArray<bool> visited(n, false);
	DynamicArray<std::size_t> finishOrder;
	finishOrder.reserve(n);

	struct DfsFrame {
		std::size_t vertex;
		std::size_t nextEdge;

		DfsFrame(std::size_t v, std::size_t e) noexcept : vertex(v), nextEdge(e) {}
	};

	DynamicArray<DfsFrame> stack;
	for (std::size_t start = 0; start < n; ++start) {
		if (visited[start]) {
			continue;
		}
		visited[start] = true;
		stack.pushBack(DfsFrame(start, 0));
		while (!stack.isEmpty()) {
			DfsFrame& top = stack.back();
			const auto& edges = indexed.adj[top.vertex];
			if (top.nextEdge < edges.size()) {
				std::size_t to = edges[top.nextEdge].to;
				++top.nextEdge;
				if (!visited[to]) {
					visited[to] = true;
					stack.pushBack(DfsFrame(to, 0));
				}
			} else {
				finishOrder.pushBack(top.vertex);
				stack.popBack();
			}
		}
	}

	DynamicArray<DynamicArray<std::size_t>> revAdj;
	revAdj.reserve(n);
	for (std::size_t i = 0; i < n; ++i) {
		revAdj.pushBack(DynamicArray<std::size_t>());
	}
	for (std::size_t u = 0; u < n; ++u) {
		for (std::size_t i = 0; i < indexed.adj[u].size(); ++i) {
			revAdj[indexed.adj[u][i].to].pushBack(u);
		}
	}

	DynamicArray<bool> visitedRev(n, false);
	DynamicArray<DynamicArray<TVertex>> components;
	DynamicArray<std::size_t> revStack;

	for (std::size_t idx = finishOrder.size(); idx > 0; --idx) {
		std::size_t start = finishOrder[idx - 1];
		if (visitedRev[start]) {
			continue;
		}
		DynamicArray<const TVertex*> compPtrs;
		visitedRev[start] = true;
		revStack.pushBack(start);

		while (!revStack.isEmpty()) {
			std::size_t u = revStack.back();
			revStack.popBack();
			compPtrs.pushBack(indexed.vertices[u]);
			for (std::size_t i = 0; i < revAdj[u].size(); ++i) {
				std::size_t prev = revAdj[u][i];
				if (!visitedRev[prev]) {
					visitedRev[prev] = true;
					revStack.pushBack(prev);
				}
			}
		}

		detail::sortVertexPointers(compPtrs);
		DynamicArray<TVertex> compValues;
		compValues.reserve(compPtrs.size());
		for (std::size_t i = 0; i < compPtrs.size(); ++i) {
			compValues.pushBack(*compPtrs[i]);
		}
		components.pushBack(std::move(compValues));
	}

	return detail::ResultFactory::buildScc(std::move(components));
}

template <typename TVertex, typename TWeight>
TopologicalSortResult<TVertex> topologicalSort(
	const DirectedGraph<TVertex, TWeight>& graph
) {
	detail::IndexedGraph<TVertex, TWeight> indexed(graph);
	std::size_t n = indexed.vertices.size();

	DynamicArray<std::size_t> inDeg(n, 0);
	for (std::size_t u = 0; u < n; ++u) {
		for (std::size_t i = 0; i < indexed.adj[u].size(); ++i) {
			++inDeg[indexed.adj[u][i].to];
		}
	}

	DynamicArray<std::size_t> queue;
	queue.reserve(n);
	for (std::size_t i = 0; i < n; ++i) {
		if (inDeg[i] == 0) {
			queue.pushBack(i);
		}
	}

	DynamicArray<TVertex> resultOrder;
	resultOrder.reserve(n);
	std::size_t head = 0;

	while (head < queue.size()) {
		std::size_t u = queue[head++];
		resultOrder.pushBack(*indexed.vertices[u]);
		for (std::size_t i = 0; i < indexed.adj[u].size(); ++i) {
			std::size_t v = indexed.adj[u][i].to;
			--inDeg[v];
			if (inDeg[v] == 0) {
				queue.pushBack(v);
			}
		}
	}

	if (resultOrder.size() != n) {
		return detail::ResultFactory::buildTopo(false, DynamicArray<TVertex>());
	}
	return detail::ResultFactory::buildTopo(true, std::move(resultOrder));
}

#endif
