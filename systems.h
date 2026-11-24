#ifndef SYSTEMS_H
#define SYSTEMS_H
#include <stdexcept>
#include <string>
#include <vector>
#include <iostream>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <numeric>
#include <random>
#include <unordered_set>
#include <utility>
#include <fstream>
#include <nlohmann/json.hpp>

using namespace std;

class Airline {
public:
    std::string AirlineCode;
    std::string AirlineName;

    Airline(std::string name, std::string code)
        : AirlineCode(code), AirlineName(name) {}
};

class Airport {
public:
    std::string name;
    std::string IATAcode;
    double coordinates[2];

    Airport(double X, double Y, std::string name, std::string IATAcode)
        : name(name), IATAcode(IATAcode) {
        coordinates[0] = X;
        coordinates[1] = Y;
    }

    Airport(std::string IATAcode)
        : name(""), IATAcode(IATAcode) {
        coordinates[0] = 0.0;
        coordinates[1] = 0.0;
    }
};

class Flight {
public:
    Airport* Airport1;
    Airport* Airport2;
    double timeOfFlight;
    double costOfFlight;
    Airline airline;
    int flightCodeNo;

    Flight(Airport* airport1, Airport* airport2, double time, double cost, Airline airline, int flightCodeNo)
        : Airport1(airport1), Airport2(airport2), timeOfFlight(time),
          costOfFlight(cost), airline(airline), flightCodeNo(flightCodeNo) {}
};

class Route {
public:
    std::vector<Airport*> Airports;
    std::vector<Flight*> Flights;

    Route(Airport* startingAirport) {
        if (startingAirport == nullptr) {
            throw std::runtime_error("Starting airport cannot be null");
        }
        Airports.push_back(startingAirport);
    }

    void PushFlight(Flight* flight) {
        if (flight == nullptr) {
            throw std::runtime_error("Cannot push null flight");
        }

        Airport* lastAirport = Airports.back();

        if (flight->Airport1 != lastAirport && flight->Airport2 != lastAirport) {
            throw std::runtime_error("Cannot push flight that doesn't connect to the last airport");
        }

        Flights.push_back(flight);

        if (flight->Airport1 == lastAirport) {
            Airports.push_back(flight->Airport2);
        } else {
            Airports.push_back(flight->Airport1);
        }
    }

    void PopLastFlight() {
        if (Flights.empty()) {
            throw std::runtime_error("Cannot pop flight off of empty route stack");
        }

        Flights.pop_back();
        Airports.pop_back();
    }

    double GetTotalFlightTime() {
        double totalTime = 0.0;
        for (Flight* f : Flights) {
            totalTime += f->timeOfFlight;
        }
        return totalTime;
    }

    double GetTotalCost() {
        double totalCost = 0.0;
        for (Flight* f : Flights) {
            totalCost += f->costOfFlight;
        }
        return totalCost;
    }
};


class Map {
public:
    Map() = default;
    Map(const Map&) = delete;
    Map& operator=(const Map&) = delete;

    ~Map() {
        for (Flight* f : Flights) delete f;
        for (Airport* a : Airports) delete a;
    }

    void CreateAirport(double X, double Y, const std::string& name, const std::string& iata) {
        for (Airport* a : Airports)
            if (a->IATAcode == iata)
                throw std::runtime_error("Duplicate airport code");
        Airports.push_back(new Airport(X, Y, name, iata));
    }

    void CreateFlight(const std::string& airport1, const std::string& airport2, double time, double cost, const Airline& airline, int flightCodeNo) {
        for (Flight* f : Flights)
            if (f->airline.AirlineCode == airline.AirlineCode &&
                f->flightCodeNo == flightCodeNo)
                throw std::runtime_error("Non-unique flight code");

        Airport *A1 = nullptr, *A2 = nullptr;
        for (Airport* a : Airports) {
            if (a->IATAcode == airport1) A1 = a;
            if (a->IATAcode == airport2) A2 = a;
            if (A1 && A2) break;
        }
        if (!A1) throw std::runtime_error("Airport 1 not found on this map");
        if (!A2) throw std::runtime_error("Airport 2 not found on this map");
        if (A1 == A2)
            throw std::runtime_error("Flight cannot start and end at the same airport");

        Flights.push_back(new Flight(A1, A2, time, cost, airline, flightCodeNo));
    }

    void GenerateRandom(int n, std::vector<Airline> airlines) {
        if (n < 10 || n > 100)
            throw std::invalid_argument("Number of airports must be between 10 and 100");
        if (airlines.empty())
            throw std::invalid_argument("At least one airline is required");

        // One pool per airline code. Each pool has the 900 possible numbers,
        // shuffled on first use and drawn from without replacement.
        struct AirlinePool {
            const Airline* airline;
            std::vector<int> numbers;
        };
        std::vector<AirlinePool> activeAirlines;
        std::unordered_set<std::string> airlineCodes;
        for (const Airline& airline : airlines) {
            if (airlineCodes.insert(airline.AirlineCode).second)
                activeAirlines.push_back({&airline, {}});
        }

        std::mt19937 rng(std::random_device{}());
        std::uniform_real_distribution<double> longitude(-180.0, 180.0);
        std::uniform_real_distribution<double> latitude(-90.0, 90.0);
        std::uniform_real_distribution<double> variation(0.70, 1.30);
        std::bernoulli_distribution supersonicChance(0.10);

        // Pick from 10 x 10 x 10 unique names. Within each group every
        // initial is different, so each combination also has a unique code.
        static const char* const prefixes[] = {
            "Ael", "Bryn", "Caer", "Dra", "Eld", "Faer", "Glyn", "Hyl", "Ith", "Jor"
        };
        static const char* const middles[] = {
            "Amber", "Briar", "Cinder", "Dusk", "Ember",
            "Frost", "Gale", "Mist", "Rune", "Silver"
        };
        static const char* const suffixes[] = {
            "Arch", "Bay", "Crest", "Dale", "Fell",
            "Haven", "Keep", "Moor", "Reach", "Vale"
        };
        std::vector<int> catalog(1000);
        std::iota(catalog.begin(), catalog.end(), 0);
        std::shuffle(catalog.begin(), catalog.end(), rng);

        // Do not discard the old map until the replacement is ready.
        Map generated;
        using Point = std::pair<double, double>;
        std::vector<Point> coordinates;
        for (int i = 0; i < n; ++i) {
            const int entry = catalog[i];
            const char* prefix = prefixes[entry / 100];
            const char* middle = middles[(entry / 10) % 10];
            const char* suffix = suffixes[entry % 10];
            const std::string name =
                std::string(prefix) + " " + middle + " " + suffix + " Airport";
            const std::string iata{prefix[0], middle[0], suffix[0]};
            Point point;
            do {
                point = {longitude(rng), latitude(rng)};
            } while (std::find(coordinates.begin(), coordinates.end(), point) !=
                     coordinates.end());
            coordinates.push_back(point);
            generated.CreateAirport(point.first, point.second, name, iata);
        }

        const int maxDegree = n * 3 / 4;
        std::vector<int> degree(n, 0);
        std::vector<std::vector<const Flight*>> pairFlights(n * n);

        // Work with unordered pairs; a flight consumes one slot at each end.
        const auto tryAddFlight = [&](int a, int b) -> bool {
            if (degree[a] >= maxDegree || degree[b] >= maxDegree ||
                activeAirlines.empty())
                return false;
            if (a > b) std::swap(a, b);
            auto& existing = pairFlights[a * n + b];

            // Start at a random carrier and check each active carrier at most once.
            std::uniform_int_distribution<std::size_t> chooseAirline(
                0, activeAirlines.size() - 1);
            std::size_t index = chooseAirline(rng);
            std::size_t checked = 0;
            for (; checked < activeAirlines.size(); ++checked) {
                const std::string& code = activeAirlines[index].airline->AirlineCode;
                if (std::none_of(existing.begin(), existing.end(),
                                 [&](const Flight* f) {
                                     return f->airline.AirlineCode == code;
                                 }))
                    break;
                if (++index == activeAirlines.size()) index = 0;
            }
            if (checked == activeAirlines.size()) return false;

            const double distance = std::hypot(
                coordinates[a].first - coordinates[b].first,
                coordinates[a].second - coordinates[b].second);
            const bool supersonic = distance > 50.0 && supersonicChance(rng);
            double cost;
            double time;
            do {
                cost = distance * 10.0 * variation(rng) * (supersonic ? 3.0 : 1.0);
                time = distance * 0.14 * variation(rng) * (supersonic ? 0.5 : 1.0);
            } while (std::any_of(existing.begin(), existing.end(),
                                 [&](const Flight* f) {
                                     return f->costOfFlight == cost ||
                                            f->timeOfFlight == time;
                                 }));

            AirlinePool& pool = activeAirlines[index];
            if (pool.numbers.empty()) {
                pool.numbers.resize(900);
                std::iota(pool.numbers.begin(), pool.numbers.end(), 100);
                std::shuffle(pool.numbers.begin(), pool.numbers.end(), rng);
            }
            generated.CreateFlight(generated.Airports[a]->IATAcode,
                                   generated.Airports[b]->IATAcode,
                                   time, cost, *pool.airline, pool.numbers.back());
            existing.push_back(generated.Flights.back());
            ++degree[a];
            ++degree[b];

            pool.numbers.pop_back();
            if (pool.numbers.empty()) {
                if (index != activeAirlines.size() - 1)
                    activeAirlines[index] = std::move(activeAirlines.back());
                activeAirlines.pop_back();
            }
            return true;
        };

        // A shuffled spanning path gives every airport at least one flight
        // and connects the full map before any degree or code pool can run out.
        std::vector<int> order(n);
        std::iota(order.begin(), order.end(), 0);
        std::shuffle(order.begin(), order.end(), rng);
        for (int i = 1; i < n; ++i) {
            if (!tryAddFlight(order[i - 1], order[i]))
                throw std::logic_error("Could not connect the generated airports");
        }

        // Keep a successful pair eligible for another airline. Remove a pair
        // as soon as it cannot accept another flight; it cannot become eligible later.
        std::vector<std::pair<int, int>> candidates;
        for (int a = 0; a < n; ++a)
            for (int b = a + 1; b < n; ++b)
                candidates.emplace_back(a, b);

        std::uniform_int_distribution<int> chooseFlightCount(n - 1, n * maxDegree / 2);
        const auto target = static_cast<std::size_t>(chooseFlightCount(rng));
        while (generated.Flights.size() < target && !candidates.empty() &&
               !activeAirlines.empty()) {
            std::uniform_int_distribution<std::size_t> choosePair(0, candidates.size() - 1);
            const auto i = choosePair(rng);
            if (!tryAddFlight(candidates[i].first, candidates[i].second)) {
                candidates[i] = candidates.back();
                candidates.pop_back();
            }
        }

        Airports.swap(generated.Airports);
        Flights.swap(generated.Flights);
    }

    void DeleteFlight(const std::string& flightCode) {
        for (auto it = Flights.begin(); it != Flights.end(); ++it) {
            std::string fullCode =
                (*it)->airline.AirlineCode + std::to_string((*it)->flightCodeNo);
            if (fullCode == flightCode) {
                DeleteFlightByPointer(it);
                return;
            }
        }
        throw std::runtime_error("Flight not found, can't be deleted");
    }

    void DeleteAirport(const std::string& IATAcode) {
        for (auto ait = Airports.begin(); ait != Airports.end(); ++ait) {
            if ((*ait)->IATAcode == IATAcode) {
                Airport* target = *ait;
                for (auto fit = Flights.begin(); fit != Flights.end();) {
                    if ((*fit)->Airport1 == target || (*fit)->Airport2 == target)
                        fit = DeleteFlightByPointer(fit);
                    else
                        ++fit;
                }
                DeleteAirportByPointer(ait);
                return;
            }
        }
        throw std::runtime_error("Airport not found, can't be deleted");
    }

   void saveToJson(const std::string& filename) {
    using nlohmann::json;

    json data = {
        {"airports", json::array()},
        {"flights", json::array()}
    };

    for (const Airport* airport : Airports) {
        data["airports"].push_back({
            {"name", airport->name},
            {"iata", airport->IATAcode},
            {"coordinates", {airport->coordinates[0], airport->coordinates[1]}}
        });
    }

    for (const Flight* flight : Flights) {
        data["flights"].push_back({
            {"airport1", flight->Airport1->IATAcode},
            {"airport2", flight->Airport2->IATAcode},
            {"time", flight->timeOfFlight},
            {"cost", flight->costOfFlight},
            {"airline", {
                {"name", flight->airline.AirlineName},
                {"code", flight->airline.AirlineCode}
            }},
            {"flightCodeNo", flight->flightCodeNo}
        });
    }

    const std::string contents = data.dump();
    std::ofstream out(filename);
    if (!out) {
        throw std::runtime_error("Cannot open JSON file for writing: " + filename);
    }

    out << contents << '\n';
    out.close();
    if (!out) {
        throw std::runtime_error("Cannot write JSON file: " + filename);
    }
}

void loadFromJson(const std::string& filename) {
    using nlohmann::json;

    std::ifstream in(filename);
    if (!in) {
        throw std::runtime_error("Cannot open JSON file for reading: " + filename);
    }

    const json data = json::parse(in);
    const json& airports = data.at("airports");
    const json& flights = data.at("flights");
    if (!airports.is_array() || !flights.is_array()) {
        throw std::runtime_error("JSON must contain airports and flights arrays");
    }

    Map loaded;
    for (const json& airport : airports) {
        const json& coordinates = airport.at("coordinates");
        if (!coordinates.is_array() || coordinates.size() != 2) {
            throw std::runtime_error("Airport coordinates must contain two numbers");
        }

        loaded.CreateAirport(coordinates.at(0).get<double>(),
                             coordinates.at(1).get<double>(),
                             airport.at("name").get<std::string>(),
                             airport.at("iata").get<std::string>());
    }

    for (const json& flight : flights) {
        const json& airline = flight.at("airline");
        loaded.CreateFlight(flight.at("airport1").get<std::string>(),
                            flight.at("airport2").get<std::string>(),
                            flight.at("time").get<double>(),
                            flight.at("cost").get<double>(),
                            Airline(airline.at("name").get<std::string>(),
                                    airline.at("code").get<std::string>()),
                            flight.at("flightCodeNo").get<int>());
    }

    Airports.swap(loaded.Airports);
    Flights.swap(loaded.Flights);
}

private:
    std::vector<Airport*> Airports;
    std::vector<Flight*> Flights;

    std::vector<Flight*>::iterator
    DeleteFlightByPointer(std::vector<Flight*>::iterator it) {
        Flight* temp = *it;
        auto next = Flights.erase(it);
        delete temp;
        return next;
    }

    void DeleteAirportByPointer(std::vector<Airport*>::iterator it) {
        Airport* temp = *it;
        Airports.erase(it);
        delete temp;
    }
};


#endif
