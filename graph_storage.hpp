#ifndef GRAPH_STORAGE_HPP
#define GRAPH_STORAGE_HPP

#include <cstddef>
#include <new>
#include <stdexcept>
#include <utility>

#include "dynamic_array.hpp"

template <typename TVertex, typename TWeight>
class AdjacencyList {
	private:
		struct StoredEdge {
			std::size_t toIndex;
			TWeight weight;

			StoredEdge(std::size_t target, const TWeight& w)
				: toIndex(target), weight(w) {}

			StoredEdge(std::size_t target, TWeight&& w)
				: toIndex(target), weight(std::move(w)) {}
		};

		struct VertexEntry {
			TVertex value;
			DynamicArray<StoredEdge> outgoing;

			explicit VertexEntry(const TVertex& v) : value(v), outgoing() {}
			explicit VertexEntry(TVertex&& v) : value(std::move(v)), outgoing() {}
		};

		DynamicArray<VertexEntry> vertices;
		DynamicArray<std::size_t> sortedIndices;
		std::size_t totalEdges;

		static bool areEqual(const TVertex& a, const TVertex& b) {
			return !(a < b) && !(b < a);
		}

		std::size_t lowerBoundPos(const TVertex& vertex) const {
			std::size_t left = 0;
			std::size_t right = sortedIndices.size();
			while (left < right) {
				std::size_t mid = left + (right - left) / 2;
				if (vertices[sortedIndices[mid]].value < vertex) {
					left = mid + 1;
				} else {
					right = mid;
				}
			}
			return left;
		}

		bool findVertexIndex(const TVertex& vertex, std::size_t& outIndex) const {
			std::size_t pos = lowerBoundPos(vertex);
			if (pos < sortedIndices.size()) {
				std::size_t idx = sortedIndices[pos];
				if (areEqual(vertices[idx].value, vertex)) {
					outIndex = idx;
					return true;
				}
			}
			return false;
		}

		bool findEdgePos(std::size_t fromIdx, std::size_t toIdx, std::size_t& outPos) const {
			const DynamicArray<StoredEdge>& list = vertices[fromIdx].outgoing;
			for (std::size_t i = 0; i < list.size(); ++i) {
				if (list[i].toIndex == toIdx) {
					outPos = i;
					return true;
				}
			}
			return false;
		}

	public:
		AdjacencyList() noexcept : vertices(), sortedIndices(), totalEdges(0) {}

		AdjacencyList(const AdjacencyList& other)
			: vertices(other.vertices),
				sortedIndices(other.sortedIndices),
				totalEdges(other.totalEdges) {}

		AdjacencyList(AdjacencyList&& other) noexcept
			: vertices(std::move(other.vertices)),
				sortedIndices(std::move(other.sortedIndices)),
				totalEdges(other.totalEdges) {
			other.totalEdges = 0;
		}

		~AdjacencyList() noexcept = default;

		AdjacencyList& operator=(const AdjacencyList& other) {
			if (this == &other) {
				return *this;
			}
			AdjacencyList temp(other);
			swap(temp);
			return *this;
		}

		AdjacencyList& operator=(AdjacencyList&& other) noexcept {
			if (this == &other) {
				return *this;
			}
			vertices = std::move(other.vertices);
			sortedIndices = std::move(other.sortedIndices);
			totalEdges = other.totalEdges;
			other.totalEdges = 0;
			return *this;
		}

		void swap(AdjacencyList& other) noexcept {
			vertices.swap(other.vertices);
			sortedIndices.swap(other.sortedIndices);
			std::swap(totalEdges, other.totalEdges);
		}

		std::size_t vertexCount() const noexcept {
			return vertices.size();
		}

		std::size_t edgeCount() const noexcept {
			return totalEdges;
		}

		bool isEmpty() const noexcept {
			return vertices.isEmpty();
		}

		void clear() noexcept {
			vertices.clear();
			sortedIndices.clear();
			totalEdges = 0;
		}

		bool hasVertex(const TVertex& vertex) const {
			std::size_t idx = 0;
			return findVertexIndex(vertex, idx);
		}

		bool addVertex(const TVertex& vertex) {
			std::size_t pos = lowerBoundPos(vertex);
			if (pos < sortedIndices.size() && areEqual(vertices[sortedIndices[pos]].value, vertex)) {
				return false;
			}
			std::size_t newIndex = vertices.size();
			if (sortedIndices.size() == sortedIndices.getCapacity()) {
				std::size_t curCap = sortedIndices.getCapacity();
				if (curCap > static_cast<std::size_t>(-1) / 2) {
					throw std::bad_alloc();
				}
				sortedIndices.reserve(curCap == 0 ? 4 : curCap * 2);
			}
			vertices.pushBack(VertexEntry(vertex));
			try {
				sortedIndices.insertAt(pos, newIndex);
			} catch (...) {
				vertices.popBack();
				throw;
			}
			return true;
		}

		bool addVertex(TVertex&& vertex) {
			std::size_t pos = lowerBoundPos(vertex);
			if (pos < sortedIndices.size() && areEqual(vertices[sortedIndices[pos]].value, vertex)) {
				return false;
			}
			std::size_t newIndex = vertices.size();
			if (sortedIndices.size() == sortedIndices.getCapacity()) {
				std::size_t curCap = sortedIndices.getCapacity();
				if (curCap > static_cast<std::size_t>(-1) / 2) {
					throw std::bad_alloc();
				}
				sortedIndices.reserve(curCap == 0 ? 4 : curCap * 2);
			}
			vertices.pushBack(VertexEntry(std::move(vertex)));
			try {
				sortedIndices.insertAt(pos, newIndex);
			} catch (...) {
				vertices.popBack();
				throw;
			}
			return true;
		}

		bool removeVertex(const TVertex& vertex) {
			std::size_t removeIdx = 0;
			if (!findVertexIndex(vertex, removeIdx)) {
				return false;
			}
			AdjacencyList rebuilt;
			rebuilt.vertices.reserve(vertices.size() - 1);
			rebuilt.sortedIndices.reserve(sortedIndices.size() - 1);

			for (std::size_t i = 0; i < vertices.size(); ++i) {
				if (i == removeIdx) {
					continue;
				}
				VertexEntry entry(vertices[i].value);
				const DynamicArray<StoredEdge>& oldEdges = vertices[i].outgoing;
				entry.outgoing.reserve(oldEdges.size());
				for (std::size_t j = 0; j < oldEdges.size(); ++j) {
					std::size_t target = oldEdges[j].toIndex;
					if (target == removeIdx) {
						continue;
					}
					std::size_t mappedTarget = target > removeIdx ? target - 1 : target;
					entry.outgoing.pushBack(StoredEdge(mappedTarget, oldEdges[j].weight));
					++rebuilt.totalEdges;
				}
				rebuilt.vertices.pushBack(std::move(entry));
			}

			for (std::size_t i = 0; i < sortedIndices.size(); ++i) {
				std::size_t idx = sortedIndices[i];
				if (idx == removeIdx) {
					continue;
				}
				rebuilt.sortedIndices.pushBack(idx > removeIdx ? idx - 1 : idx);
			}

			swap(rebuilt);
			return true;
		}

		bool hasEdge(const TVertex& from, const TVertex& to) const {
			std::size_t fromIdx = 0;
			std::size_t toIdx = 0;
			if (!findVertexIndex(from, fromIdx) || !findVertexIndex(to, toIdx)) {
				return false;
			}
			std::size_t edgePos = 0;
			return findEdgePos(fromIdx, toIdx, edgePos);
		}

		bool addEdge(const TVertex& from, const TVertex& to, const TWeight& weight) {
			std::size_t fromIdx = 0;
			std::size_t toIdx = 0;
			if (!findVertexIndex(from, fromIdx) || !findVertexIndex(to, toIdx)) {
				throw std::out_of_range("Graph::addEdge: vertex not found");
			}
			std::size_t edgePos = 0;
			if (findEdgePos(fromIdx, toIdx, edgePos)) {
				return false;
			}
			vertices[fromIdx].outgoing.pushBack(StoredEdge(toIdx, weight));
			++totalEdges;
			return true;
		}

		bool addEdge(const TVertex& from, const TVertex& to, TWeight&& weight) {
			std::size_t fromIdx = 0;
			std::size_t toIdx = 0;
			if (!findVertexIndex(from, fromIdx) || !findVertexIndex(to, toIdx)) {
				throw std::out_of_range("Graph::addEdge: vertex not found");
			}
			std::size_t edgePos = 0;
			if (findEdgePos(fromIdx, toIdx, edgePos)) {
				return false;
			}
			vertices[fromIdx].outgoing.pushBack(StoredEdge(toIdx, std::move(weight)));
			++totalEdges;
			return true;
		}

		void updateEdgeWeight(const TVertex& from, const TVertex& to, const TWeight& weight) {
			std::size_t fromIdx = 0;
			std::size_t toIdx = 0;
			if (!findVertexIndex(from, fromIdx) || !findVertexIndex(to, toIdx)) {
				throw std::out_of_range("Graph::updateEdgeWeight: vertex not found");
			}
			std::size_t edgePos = 0;
			if (!findEdgePos(fromIdx, toIdx, edgePos)) {
				throw std::out_of_range("Graph::updateEdgeWeight: edge not found");
			}
			TWeight copy(weight);
			std::swap(vertices[fromIdx].outgoing[edgePos].weight, copy);
		}

		void updateEdgeWeight(const TVertex& from, const TVertex& to, TWeight&& weight) {
			std::size_t fromIdx = 0;
			std::size_t toIdx = 0;
			if (!findVertexIndex(from, fromIdx) || !findVertexIndex(to, toIdx)) {
				throw std::out_of_range("Graph::updateEdgeWeight: vertex not found");
			}
			std::size_t edgePos = 0;
			if (!findEdgePos(fromIdx, toIdx, edgePos)) {
				throw std::out_of_range("Graph::updateEdgeWeight: edge not found");
			}
			TWeight moved(std::move(weight));
			std::swap(vertices[fromIdx].outgoing[edgePos].weight, moved);
		}

		bool removeEdge(const TVertex& from, const TVertex& to) {
			std::size_t fromIdx = 0;
			std::size_t toIdx = 0;
			if (!findVertexIndex(from, fromIdx) || !findVertexIndex(to, toIdx)) {
				return false;
			}
			std::size_t edgePos = 0;
			if (!findEdgePos(fromIdx, toIdx, edgePos)) {
				return false;
			}
			vertices[fromIdx].outgoing.removeAt(edgePos);
			--totalEdges;
			return true;
		}

		const TWeight& getEdgeWeight(const TVertex& from, const TVertex& to) const {
			std::size_t fromIdx = 0;
			std::size_t toIdx = 0;
			if (!findVertexIndex(from, fromIdx) || !findVertexIndex(to, toIdx)) {
				throw std::out_of_range("Graph::getEdgeWeight: vertex not found");
			}
			std::size_t edgePos = 0;
			if (!findEdgePos(fromIdx, toIdx, edgePos)) {
				throw std::out_of_range("Graph::getEdgeWeight: edge not found");
			}
			return vertices[fromIdx].outgoing[edgePos].weight;
		}

		std::size_t outDegree(const TVertex& vertex) const {
			std::size_t idx = 0;
			if (!findVertexIndex(vertex, idx)) {
				throw std::out_of_range("Graph::outDegree: vertex not found");
			}
			return vertices[idx].outgoing.size();
		}

		std::size_t inDegree(const TVertex& vertex) const {
			std::size_t targetIdx = 0;
			if (!findVertexIndex(vertex, targetIdx)) {
				throw std::out_of_range("Graph::inDegree: vertex not found");
			}
			std::size_t count = 0;
			for (std::size_t i = 0; i < vertices.size(); ++i) {
				const DynamicArray<StoredEdge>& list = vertices[i].outgoing;
				for (std::size_t j = 0; j < list.size(); ++j) {
					if (list[j].toIndex == targetIdx) {
						++count;
					}
				}
			}
			return count;
		}

		template <typename Func>
		void forEachVertex(Func&& callback) const {
			for (std::size_t i = 0; i < sortedIndices.size(); ++i) {
				const TVertex& vertex = vertices[sortedIndices[i]].value;
				callback(vertex);
			}
		}

		template <typename Func>
		void forEachOutgoingEdge(const TVertex& from, Func&& callback) const {
			std::size_t fromIdx = 0;
			if (!findVertexIndex(from, fromIdx)) {
				throw std::out_of_range("Graph::forEachOutgoingEdge: vertex not found");
			}
			const DynamicArray<StoredEdge>& list = vertices[fromIdx].outgoing;
			for (std::size_t i = 0; i < list.size(); ++i) {
				const TVertex& to = vertices[list[i].toIndex].value;
				const TWeight& weight = list[i].weight;
				callback(to, weight);
			}
		}

		template <typename Func>
		void forEachEdge(Func&& callback) const {
			for (std::size_t i = 0; i < sortedIndices.size(); ++i) {
				std::size_t fromIdx = sortedIndices[i];
				const TVertex& from = vertices[fromIdx].value;
				const DynamicArray<StoredEdge>& list = vertices[fromIdx].outgoing;
				for (std::size_t j = 0; j < list.size(); ++j) {
					const TVertex& to = vertices[list[j].toIndex].value;
					const TWeight& weight = list[j].weight;
					callback(from, to, weight);
				}
			}
		}
};

#endif
