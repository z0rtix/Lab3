#ifndef GRAPH_GENERATOR_HPP
#define GRAPH_GENERATOR_HPP

#include <climits>
#include <cstddef>
#include <random>
#include <stdexcept>
#include <utility>

#include "directed_graph.hpp"
#include "dynamic_array.hpp"

inline DirectedGraph<int, int> generateRandomGraph(
	std::size_t vertexCount,
	std::size_t edgeCount,
	int minWeight,
	int maxWeight,
	unsigned int seed
) {
	if (minWeight > maxWeight) {
		throw std::invalid_argument("generateRandomGraph: minWeight > maxWeight");
	}
	if (vertexCount > static_cast<std::size_t>(INT_MAX)) {
		throw std::invalid_argument("generateRandomGraph: vertexCount exceeds int range");
	}
	DirectedGraph<int, int> graph;
	if (vertexCount == 0) {
		return graph;
	}

	for (std::size_t i = 0; i < vertexCount; ++i) {
		graph.addVertex(static_cast<int>(i));
	}

	std::size_t maxPossibleEdges = vertexCount * (vertexCount - 1);
	if (edgeCount > maxPossibleEdges) {
		edgeCount = maxPossibleEdges;
	}

	std::mt19937 rng(seed);
	std::uniform_int_distribution<std::size_t> vDist(0, vertexCount - 1);
	std::uniform_int_distribution<int> wDist(minWeight, maxWeight);

	std::size_t added = 0;
	if (vertexCount > 1 && edgeCount >= vertexCount - 1) {
		for (std::size_t i = 0; i + 1 < vertexCount && added < edgeCount; ++i) {
			if (graph.addEdge(static_cast<int>(i), static_cast<int>(i + 1), wDist(rng))) {
				++added;
			}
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
		if (graph.addEdge(static_cast<int>(u), static_cast<int>(v), wDist(rng))) {
			++added;
		}
	}

	if (added < edgeCount) {
		for (std::size_t u = 0; u < vertexCount && added < edgeCount; ++u) {
			for (std::size_t v = 0; v < vertexCount && added < edgeCount; ++v) {
				if (u == v) {
					continue;
				}
				if (graph.addEdge(static_cast<int>(u), static_cast<int>(v), wDist(rng))) {
					++added;
				}
			}
		}
	}

	return graph;
}

inline DirectedGraph<int, int> generateRandomDag(
	std::size_t vertexCount,
	std::size_t edgeCount,
	int minWeight,
	int maxWeight,
	unsigned int seed
) {
	if (minWeight > maxWeight) {
		throw std::invalid_argument("generateRandomDag: minWeight > maxWeight");
	}
	if (vertexCount > static_cast<std::size_t>(INT_MAX)) {
		throw std::invalid_argument("generateRandomDag: vertexCount exceeds int range");
	}
	DirectedGraph<int, int> graph;
	if (vertexCount == 0) {
		return graph;
	}

	DynamicArray<int> perm;
	perm.reserve(vertexCount);
	for (std::size_t i = 0; i < vertexCount; ++i) {
		perm.pushBack(static_cast<int>(i));
		graph.addVertex(static_cast<int>(i));
	}

	std::mt19937 rng(seed);
	for (std::size_t i = vertexCount; i > 1; --i) {
		std::uniform_int_distribution<std::size_t> d(0, i - 1);
		std::size_t j = d(rng);
		std::swap(perm[i - 1], perm[j]);
	}

	std::size_t maxPossibleEdges = (vertexCount * (vertexCount - 1)) / 2;
	if (edgeCount > maxPossibleEdges) {
		edgeCount = maxPossibleEdges;
	}

	std::uniform_int_distribution<std::size_t> posDist(0, vertexCount - 1);
	std::uniform_int_distribution<int> wDist(minWeight, maxWeight);

	std::size_t added = 0;
	std::size_t attempts = 0;
	std::size_t maxAttempts = edgeCount * 10 + 100;
	while (added < edgeCount && attempts < maxAttempts) {
		++attempts;
		std::size_t a = posDist(rng);
		std::size_t b = posDist(rng);
		if (a == b) {
			continue;
		}
		if (a > b) {
			std::swap(a, b);
		}
		if (graph.addEdge(perm[a], perm[b], wDist(rng))) {
			++added;
		}
	}

	if (added < edgeCount) {
		for (std::size_t a = 0; a < vertexCount && added < edgeCount; ++a) {
			for (std::size_t b = a + 1; b < vertexCount && added < edgeCount; ++b) {
				if (graph.addEdge(perm[a], perm[b], wDist(rng))) {
					++added;
				}
			}
		}
	}

	return graph;
}

#endif
