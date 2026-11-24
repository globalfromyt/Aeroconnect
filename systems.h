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


using namespace std;

class Airline {

};

class Airport {

};

class Flight {

};

class Route {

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
            if (a->name == name)
                throw std::runtime_error("Duplicate airport name");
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

    Route FindFastestRoute(const std::string& airport1code, const std::string& airport2code) {
        return Dijkstra(airport1code, airport2code, false);
    }

    Route FindCheapestRoute(const std::string& airport1code, const std::string& airport2code) {
        return Dijkstra(airport1code, airport2code, true);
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



    Route Dijkstra(const std::string& airport1code, const std::string& airport2code, bool weighByCost) const {
        using Index = std::vector<Airport*>::size_type;
        const Index n = Airports.size();

        // Use n as the sentinel for "not found."
        Index start = n;
        Index destination = n;

        for (Index i = 0; i < n; ++i) {
            if (Airports[i]->IATAcode == airport1code) {
                start = i;
            }
            if (Airports[i]->IATAcode == airport2code) {
                destination = i;
            }
        }

        if (start == n) {
            throw std::runtime_error("Airport not found: " + airport1code);
        }
        if (destination == n) {
            throw std::runtime_error("Airport not found: " + airport2code);
        }

        if (start == destination) {
            return Route(Airports[start]);
        }

        const auto weightOf = [weighByCost](const Flight* flight) -> double {
            return weighByCost ? flight->costOfFlight : flight->timeOfFlight;
        };

        // Dijkstra requires nonnegative edge weights.
        for (const Flight* flight : Flights) {
            if (weightOf(flight) < 0.0) {
                throw std::runtime_error(
                    "Dijkstra's algorithm requires nonnegative flight weights");
            }
        }

        std::vector<double> distance(n, 0.0);
        std::vector<bool> reached(n, false);
        std::vector<bool> settled(n, false);
        std::vector<Index> previousAirport(n, n);
        std::vector<Flight*> previousFlight(n, nullptr);

        reached[start] = true;

        while (true) {
            Index current = n;
            for (Index i = 0; i < n; ++i) {
                if (reached[i] && !settled[i] &&
                    (current == n || distance[i] < distance[current])) {
                    current = i;
                }
            }

            if (current == n || current == destination) {
                break;
            }

            settled[current] = true;

            for (Flight* flight : Flights) {
                if (flight->Airport1 != Airports[current]) {
                    continue;
                }

                // Find the index of this flight's destination airport.
                Index next = 0;
                while (next < n && Airports[next] != flight->Airport2) {
                    ++next;
                }

                if (next == n || settled[next]) {
                    continue;
                }

                const double candidate = distance[current] + weightOf(flight);
                if (!reached[next] || candidate < distance[next]) {
                    distance[next] = candidate;
                    reached[next] = true;
                    previousAirport[next] = current;
                    previousFlight[next] = flight;
                }
            }
        }

        if (!reached[destination]) {
            throw std::runtime_error(
                "No route from " + airport1code + " to " + airport2code);
        }

        // Backtracking finds flights last-to-first.
        std::vector<Flight*> reversedFlights;
        for (Index i = destination; i != start; i = previousAirport[i]) {
            reversedFlights.push_back(previousFlight[i]);
        }

        // Push flights into the Route in travel order.
        Route route(Airports[start]);
        for (auto it = reversedFlights.rbegin(); it != reversedFlights.rend(); ++it) {
            route.pushFlight(*it);
        }

        return route;
    }
};


#endif
