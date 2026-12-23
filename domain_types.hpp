#ifndef DOMAIN_TYPES_HPP
#define DOMAIN_TYPES_HPP

#include <cstdlib>
#include <iostream>
#include <string>
#include <utility>

class Station {
	private:
		int id;
		std::string name;

	public:
		explicit Station(int stationId, std::string stationName)
			: id(stationId), name(std::move(stationName)) {}

		Station(const Station& other) = default;
		Station(Station&& other) noexcept = default;
		~Station() noexcept = default;

		Station& operator=(const Station& other) = default;
		Station& operator=(Station&& other) noexcept = default;

		int getId() const noexcept {
			return id;
		}

		const std::string& getName() const noexcept {
			return name;
		}

		bool operator<(const Station& other) const {
			if (id != other.id) {
				return id < other.id;
			}
			return name < other.name;
		}
};

inline std::ostream& operator<<(std::ostream& os, const Station& station) {
	os << "#" << station.getId() << " " << station.getName();
	return os;
}

class TravelTime {
	private:
		int totalMinutes;

	public:
		explicit TravelTime(int minutes) noexcept : totalMinutes(minutes) {}

		explicit TravelTime(int hours, int minutes) noexcept
			: totalMinutes(hours * 60 + minutes) {}

		TravelTime(const TravelTime& other) noexcept = default;
		TravelTime(TravelTime&& other) noexcept = default;
		~TravelTime() noexcept = default;

		TravelTime& operator=(const TravelTime& other) noexcept = default;
		TravelTime& operator=(TravelTime&& other) noexcept = default;

		int getTotalMinutes() const noexcept {
			return totalMinutes;
		}

		bool operator<(const TravelTime& other) const noexcept {
			return totalMinutes < other.totalMinutes;
		}

		TravelTime operator+(const TravelTime& other) const noexcept {
			return TravelTime(totalMinutes + other.totalMinutes);
		}
};

inline std::ostream& operator<<(std::ostream& os, const TravelTime& time) {
	int total = time.getTotalMinutes();
	if (total < 0) {
		os << "-";
		total = -total;
	}
	int hours = total / 60;
	int mins = total % 60;
	os << hours << "ч ";
	if (mins < 10) {
		os << "0";
	}
	os << mins << "м";
	return os;
}

#endif
