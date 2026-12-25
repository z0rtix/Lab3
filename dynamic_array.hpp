#ifndef DYNAMIC_ARRAY_HPP
#define DYNAMIC_ARRAY_HPP

#include <cstddef>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <utility>

template <typename T>
class DynamicArray {
	private:
		T* data;
		std::size_t length;
		std::size_t capacity;

		static T* allocateRaw(std::size_t count) {
			if (count == 0) {
				return nullptr;
			}
			if (count > static_cast<std::size_t>(-1) / sizeof(T)) {
				throw std::bad_alloc();
			}
			return static_cast<T*>(::operator new(sizeof(T) * count));
		}

		static void destroyRange(T* ptr, std::size_t count) noexcept {
			for (std::size_t i = count; i > 0; --i) {
				ptr[i - 1].~T();
			}
		}

		void reallocate(std::size_t newCapacity) {
			T* newData = allocateRaw(newCapacity);
			std::size_t constructed = 0;
			try {
				for (std::size_t i = 0; i < length; ++i) {
					new (newData + i) T(std::move_if_noexcept(data[i]));
					++constructed;
				}
			} catch (...) {
				destroyRange(newData, constructed);
				::operator delete(newData);
				throw;
			}
			destroyRange(data, length);
			::operator delete(data);
			data = newData;
			capacity = newCapacity;
		}

		std::size_t nextCapacity() const {
			if (capacity == 0) {
				return 4;
			}
			if (capacity > static_cast<std::size_t>(-1) / 2) {
				throw std::bad_alloc();
			}
			return capacity * 2;
		}

	public:
		DynamicArray() noexcept : data(nullptr), length(0), capacity(0) {}

		explicit DynamicArray(std::size_t initialCapacity) : data(nullptr), length(0), capacity(0) {
			if (initialCapacity > 0) {
				data = allocateRaw(initialCapacity);
				capacity = initialCapacity;
			}
		}

		DynamicArray(std::size_t count, const T& value) : data(nullptr), length(0), capacity(0) {
			if (count == 0) {
				return;
			}
			T* newData = allocateRaw(count);
			std::size_t constructed = 0;
			try {
				for (std::size_t i = 0; i < count; ++i) {
					new (newData + i) T(value);
					++constructed;
				}
			} catch (...) {
				destroyRange(newData, constructed);
				::operator delete(newData);
				throw;
			}
			data = newData;
			length = count;
			capacity = count;
		}

		DynamicArray(const DynamicArray& other) : data(nullptr), length(0), capacity(0) {
			if (other.length == 0) {
				return;
			}
			T* newData = allocateRaw(other.length);
			std::size_t constructed = 0;
			try {
				for (std::size_t i = 0; i < other.length; ++i) {
					new (newData + i) T(other.data[i]);
					++constructed;
				}
			} catch (...) {
				destroyRange(newData, constructed);
				::operator delete(newData);
				throw;
			}
			data = newData;
			length = other.length;
			capacity = other.length;
		}

		DynamicArray(DynamicArray&& other) noexcept
			: data(other.data), length(other.length), capacity(other.capacity) {
			other.data = nullptr;
			other.length = 0;
			other.capacity = 0;
		}

		~DynamicArray() noexcept {
			destroyRange(data, length);
			::operator delete(data);
		}

		DynamicArray& operator=(const DynamicArray& other) {
			if (this == &other) {
				return *this;
			}
			DynamicArray temp(other);
			swap(temp);
			return *this;
		}

		DynamicArray& operator=(DynamicArray&& other) noexcept {
			if (this == &other) {
				return *this;
			}
			destroyRange(data, length);
			::operator delete(data);
			data = other.data;
			length = other.length;
			capacity = other.capacity;
			other.data = nullptr;
			other.length = 0;
			other.capacity = 0;
			return *this;
		}

		void swap(DynamicArray& other) noexcept {
			std::swap(data, other.data);
			std::swap(length, other.length);
			std::swap(capacity, other.capacity);
		}

		std::size_t size() const noexcept {
			return length;
		}

		std::size_t getCapacity() const noexcept {
			return capacity;
		}

		bool isEmpty() const noexcept {
			return length == 0;
		}

		void reserve(std::size_t newCapacity) {
			if (newCapacity > capacity) {
				reallocate(newCapacity);
			}
		}

		void clear() noexcept {
			destroyRange(data, length);
			length = 0;
		}

		void pushBack(const T& value) {
			if (length == capacity) {
				std::size_t newCap = nextCapacity();
				T* newData = allocateRaw(newCap);
				bool tailConstructed = false;
				std::size_t constructed = 0;
				try {
					new (newData + length) T(value);
					tailConstructed = true;
					for (std::size_t i = 0; i < length; ++i) {
						new (newData + i) T(std::move_if_noexcept(data[i]));
						++constructed;
					}
				} catch (...) {
					destroyRange(newData, constructed);
					if (tailConstructed) {
						newData[length].~T();
					}
					::operator delete(newData);
					throw;
				}
				destroyRange(data, length);
				::operator delete(data);
				data = newData;
				capacity = newCap;
				++length;
				return;
			}
			new (data + length) T(value);
			++length;
		}

		void pushBack(T&& value) {
			if (length == capacity) {
				std::size_t newCap = nextCapacity();
				T* newData = allocateRaw(newCap);
				bool tailConstructed = false;
				std::size_t constructed = 0;
				try {
					new (newData + length) T(std::move(value));
					tailConstructed = true;
					for (std::size_t i = 0; i < length; ++i) {
						new (newData + i) T(std::move_if_noexcept(data[i]));
						++constructed;
					}
				} catch (...) {
					destroyRange(newData, constructed);
					if (tailConstructed) {
						newData[length].~T();
					}
					::operator delete(newData);
					throw;
				}
				destroyRange(data, length);
				::operator delete(data);
				data = newData;
				capacity = newCap;
				++length;
				return;
			}
			new (data + length) T(std::move(value));
			++length;
		}

		void popBack() {
			if (length == 0) {
				throw std::out_of_range("DynamicArray::popBack: array is empty");
			}
			data[length - 1].~T();
			--length;
		}

		void removeAt(std::size_t index) {
			if (index >= length) {
				throw std::out_of_range("DynamicArray::removeAt: index out of range");
			}
			if constexpr (std::is_nothrow_move_assignable_v<T>) {
				for (std::size_t i = index; i + 1 < length; ++i) {
					data[i] = std::move(data[i + 1]);
				}
				data[length - 1].~T();
				--length;
			} else {
				DynamicArray next;
				next.reserve(length - 1);
				for (std::size_t i = 0; i < length; ++i) {
					if (i != index) {
						next.pushBack(data[i]);
					}
				}
				swap(next);
			}
		}

		void insertAt(std::size_t index, const T& value) {
			if (index > length) {
				throw std::out_of_range("DynamicArray::insertAt: index out of range");
			}
			if constexpr (std::is_nothrow_move_constructible_v<T> && std::is_nothrow_move_assignable_v<T>) {
				if (length < capacity) {
					T copy(value);
					if (index == length) {
						new (data + length) T(std::move(copy));
					} else {
						new (data + length) T(std::move(data[length - 1]));
						for (std::size_t i = length - 1; i > index; --i) {
							data[i] = std::move(data[i - 1]);
						}
						data[index] = std::move(copy);
					}
					++length;
					return;
				}
			}

			std::size_t newCap = (length == capacity) ? nextCapacity() : capacity;
			T* newData = allocateRaw(newCap);
			bool insertedConstructed = false;
			std::size_t leftConstructed = 0;
			std::size_t rightConstructed = 0;
			try {
				new (newData + index) T(value);
				insertedConstructed = true;
				for (std::size_t i = 0; i < index; ++i) {
					new (newData + i) T(std::move_if_noexcept(data[i]));
					++leftConstructed;
				}
				for (std::size_t i = index; i < length; ++i) {
					new (newData + i + 1) T(std::move_if_noexcept(data[i]));
					++rightConstructed;
				}
			} catch (...) {
				destroyRange(newData + index + 1, rightConstructed);
				destroyRange(newData, leftConstructed);
				if (insertedConstructed) {
					newData[index].~T();
				}
				::operator delete(newData);
				throw;
			}
			destroyRange(data, length);
			::operator delete(data);
			data = newData;
			capacity = newCap;
			++length;
		}

		T& operator[](std::size_t index) noexcept {
			return data[index];
		}

		const T& operator[](std::size_t index) const noexcept {
			return data[index];
		}

		T& at(std::size_t index) {
			if (index >= length) {
				throw std::out_of_range("DynamicArray::at: index out of range");
			}
			return data[index];
		}

		const T& at(std::size_t index) const {
			if (index >= length) {
				throw std::out_of_range("DynamicArray::at: index out of range");
			}
			return data[index];
		}

		T& front() {
			if (length == 0) {
				throw std::out_of_range("DynamicArray::front: array is empty");
			}
			return data[0];
		}

		const T& front() const {
			if (length == 0) {
				throw std::out_of_range("DynamicArray::front: array is empty");
			}
			return data[0];
		}

		T& back() {
			if (length == 0) {
				throw std::out_of_range("DynamicArray::back: array is empty");
			}
			return data[length - 1];
		}

		const T& back() const {
			if (length == 0) {
				throw std::out_of_range("DynamicArray::back: array is empty");
			}
			return data[length - 1];
		}
};

#endif
