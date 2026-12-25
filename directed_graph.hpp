#ifndef DIRECTED_GRAPH_HPP
#define DIRECTED_GRAPH_HPP

#include <cstddef>
#include <iostream>
#include <utility>

#include "graph_storage.hpp"

template <typename TVertex, typename TWeight>
class DirectedGraph {
	private:
		AdjacencyList<TVertex, TWeight> storage;

	public:
		DirectedGraph() noexcept = default;
		DirectedGraph(const DirectedGraph& other) = default;
		DirectedGraph(DirectedGraph&& other) noexcept = default;
		~DirectedGraph() noexcept = default;

		DirectedGraph& operator=(const DirectedGraph& other) {
			if (this == &other) {
				return *this;
			}
			DirectedGraph temp(other);
			swap(temp);
			return *this;
		}

		DirectedGraph& operator=(DirectedGraph&& other) noexcept {
			if (this == &other) {
				return *this;
			}
			storage = std::move(other.storage);
			return *this;
		}

		void swap(DirectedGraph& other) noexcept {
			storage.swap(other.storage);
		}

		std::size_t vertexCount() const noexcept {
			return storage.vertexCount();
		}

		std::size_t edgeCount() const noexcept {
			return storage.edgeCount();
		}

		bool isEmpty() const noexcept {
			return storage.isEmpty();
		}

		void clear() noexcept {
			storage.clear();
		}

		bool hasVertex(const TVertex& vertex) const {
			return storage.hasVertex(vertex);
		}

		bool addVertex(const TVertex& vertex) {
			return storage.addVertex(vertex);
		}

		bool addVertex(TVertex&& vertex) {
			return storage.addVertex(std::move(vertex));
		}

		bool removeVertex(const TVertex& vertex) {
			return storage.removeVertex(vertex);
		}

		bool hasEdge(const TVertex& from, const TVertex& to) const {
			return storage.hasEdge(from, to);
		}

		bool addEdge(const TVertex& from, const TVertex& to, const TWeight& weight) {
			return storage.addEdge(from, to, weight);
		}

		bool addEdge(const TVertex& from, const TVertex& to, TWeight&& weight) {
			return storage.addEdge(from, to, std::move(weight));
		}

		void updateEdgeWeight(const TVertex& from, const TVertex& to, const TWeight& weight) {
			storage.updateEdgeWeight(from, to, weight);
		}

		void updateEdgeWeight(const TVertex& from, const TVertex& to, TWeight&& weight) {
			storage.updateEdgeWeight(from, to, std::move(weight));
		}

		bool removeEdge(const TVertex& from, const TVertex& to) {
			return storage.removeEdge(from, to);
		}

		const TWeight& getEdgeWeight(const TVertex& from, const TVertex& to) const {
			return storage.getEdgeWeight(from, to);
		}

		std::size_t outDegree(const TVertex& vertex) const {
			return storage.outDegree(vertex);
		}

		std::size_t inDegree(const TVertex& vertex) const {
			return storage.inDegree(vertex);
		}

		template <typename Func>
		void forEachVertex(Func&& callback) const {
			storage.forEachVertex(std::forward<Func>(callback));
		}

		template <typename Func>
		void forEachOutgoingEdge(const TVertex& from, Func&& callback) const {
			storage.forEachOutgoingEdge(from, std::forward<Func>(callback));
		}

		template <typename Func>
		void forEachEdge(Func&& callback) const {
			storage.forEachEdge(std::forward<Func>(callback));
		}

		void print(std::ostream& os = std::cout) const {
			bool useColor = (&os == &std::cout);
			const char* cyan = useColor ? "\033[36m" : "";
			const char* green = useColor ? "\033[32m" : "";
			const char* yellow = useColor ? "\033[33m" : "";
			const char* reset = useColor ? "\033[0m" : "";

			os << cyan << "Ориентированный граф" << reset
				<< " (вершин: " << green << vertexCount() << reset
				<< ", дуг: " << green << edgeCount() << reset << ")\n";

			if (isEmpty()) {
				os << yellow << "  (граф пуст)" << reset << "\n";
				return;
			}

			forEachVertex([&](const TVertex& from) {
				os << "  " << green << from << reset << " -> ";
				bool first = true;
				forEachOutgoingEdge(from, [&](const TVertex& to, const TWeight& weight) {
					if (!first) {
						os << ", ";
					}
					os << to << " [" << weight << "]";
					first = false;
				});
				if (first) {
					os << yellow << "нет исходящих дуг" << reset;
				}
				os << "\n";
			});
		}
};

#endif
