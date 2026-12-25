#ifndef MIN_HEAP_HPP
#define MIN_HEAP_HPP

#include <cstddef>
#include <stdexcept>
#include <utility>

#include "dynamic_array.hpp"

template <typename T>
class MinHeap {
	private:
		DynamicArray<T> items;

		void siftUp(std::size_t index) {
			while (index > 0) {
				std::size_t parent = (index - 1) / 2;
				if (items[index] < items[parent]) {
					std::swap(items[index], items[parent]);
					index = parent;
				} else {
					break;
				}
			}
		}

		void siftDown(std::size_t index) {
			std::size_t count = items.size();
			while (true) {
				std::size_t left = 2 * index + 1;
				std::size_t right = 2 * index + 2;
				std::size_t smallest = index;

				if (left < count && items[left] < items[smallest]) {
					smallest = left;
				}
				if (right < count && items[right] < items[smallest]) {
					smallest = right;
				}
				if (smallest == index) {
					break;
				}
				std::swap(items[index], items[smallest]);
				index = smallest;
			}
		}

	public:
		MinHeap() noexcept = default;
		MinHeap(const MinHeap& other) = default;
		MinHeap(MinHeap&& other) noexcept = default;
		~MinHeap() noexcept = default;

		MinHeap& operator=(const MinHeap& other) {
			if (this == &other) {
				return *this;
			}
			MinHeap temp(other);
			swap(temp);
			return *this;
		}

		MinHeap& operator=(MinHeap&& other) noexcept {
			if (this == &other) {
				return *this;
			}
			items = std::move(other.items);
			return *this;
		}

		void swap(MinHeap& other) noexcept {
			items.swap(other.items);
		}

		std::size_t size() const noexcept {
			return items.size();
		}

		bool isEmpty() const noexcept {
			return items.isEmpty();
		}

		void clear() noexcept {
			items.clear();
		}

		void reserve(std::size_t capacity) {
			items.reserve(capacity);
		}

		void push(const T& value) {
			items.pushBack(value);
			siftUp(items.size() - 1);
		}

		void push(T&& value) {
			items.pushBack(std::move(value));
			siftUp(items.size() - 1);
		}

		const T& peek() const {
			if (items.isEmpty()) {
				throw std::out_of_range("MinHeap::peek: heap is empty");
			}
			return items[0];
		}

		T extractMin() {
			if (items.isEmpty()) {
				throw std::out_of_range("MinHeap::extractMin: heap is empty");
			}
			T result(std::move_if_noexcept(items[0]));
			if (items.size() > 1) {
				items[0] = std::move_if_noexcept(items[items.size() - 1]);
				items.popBack();
				siftDown(0);
			} else {
				items.popBack();
			}
			return result;
		}
};

#endif
