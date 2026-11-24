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
#include <iomanip>
#include <limits>
#include <locale>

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

    void PrintRoute() {
        std::cout << Airports.front()->IATAcode;

        for (std::size_t i = 0; i < Flights.size(); ++i) {
            const Flight* flight = Flights[i];
            std::cout << " -> " << flight->airline.AirlineCode
                    << flight->flightCodeNo
                    << " -> " << Airports[i + 1]->IATAcode;
        }

        std::cout << "\nTotal flight time: " << GetTotalFlightTime()
                << "\nTotal cost: " << GetTotalCost() << '\n';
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
            "Ash", "Brook", "Clay", "Dover", "Elm", "Fair", "Glen", "Harp", "Ivy", "Jasper"
        };
        static const char* const middles[] = {
            "Auburn", "Birch", "Cedar", "Daisy", "Eagle",
            "Forest", "Garden", "Maple", "River", "Willow"
        };
        static const char* const suffixes[] = {
            "Airport", "Central", "International", "Gateway", "Metropolitan",
            "Regional", "Municipal", "Field", "National", "Executive"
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

    void PrintInfo(const std::string& airportNameOrCode = "", std::ostream& out = std::cout) const {
    const auto printAirport = [&out](const Airport& airport) {
        out << airport.name << " (" << airport.IATAcode << ")"
            << " | Coordinates: (" << airport.coordinates[0]
            << ", " << airport.coordinates[1] << ")\n";
    };

    const auto printFlight = [&out](const Flight& flight) {
        out << "  " << flight.airline.AirlineCode << flight.flightCodeNo
            << " (" << flight.airline.AirlineName << "): "
            << flight.Airport1->IATAcode << " <-> "
            << flight.Airport2->IATAcode
            << " | Time: " << flight.timeOfFlight
            << " | Cost: " << flight.costOfFlight << '\n';
    };

    if (airportNameOrCode.empty()) {
        out << "Airports (" << Airports.size() << "):\n";
        for (const Airport* airport : Airports) {
            printAirport(*airport);
        }

        out << "Flights (" << Flights.size() << "):\n";
        for (const Flight* flight : Flights) {
            printFlight(*flight);
        }
        return;
    }

    const Airport* selected = nullptr;
    for (const Airport* airport : Airports) {
        if (airport->IATAcode == airportNameOrCode) {
            selected = airport;
            break;
        }
        if (airport->name == airportNameOrCode) {
            selected = airport;
        }
    }

    if (!selected) {
        throw std::runtime_error("Airport not found: " + airportNameOrCode);
    }

    printAirport(*selected);
    out << "Connected flights:\n";

    bool hasFlights = false;
    for (const Flight* flight : Flights) {
        if (flight->Airport1 == selected || flight->Airport2 == selected) {
            printFlight(*flight);
            hasFlights = true;
        }
    }

    if (!hasFlights) {
        out << "  None\n";
    }
}

    void LoadFromFile(const std::string& filename) {
        std::ifstream in(filename);
        if (!in) {
            throw std::runtime_error("Cannot open map file for reading: " + filename);
        }
        in.imbue(std::locale::classic());

        Map loaded;

        const auto invalid = [&](const std::string& reason) {
            throw std::runtime_error("Invalid map file '" + filename + "': " + reason);
        };

        // Each field must end at whitespace or EOF. This prevents malformed
        // input such as 12.3.4 from being read as two separate numbers.
        const auto readField = [&](auto&& value) {
            if (!(in >> value)) {
                invalid("missing or malformed field");
            }
            if (!in.eof()) {
                const int next = in.peek();
                if (next != std::char_traits<char>::eof() &&
                    !std::isspace(static_cast<char>(next), std::locale::classic())) {
                    invalid("missing whitespace between fields");
                }
            }
        };

        const auto readQuoted = [&](std::string& value) {
            in >> std::ws;
            if (in.peek() != '"') {
                invalid("expected a quoted string");
            }
            readField(std::quoted(value));
        };

        const auto expect = [&](const char* expected) {
            std::string token;
            readField(token);
            if (token != expected) {
                invalid(std::string("expected ") + expected);
            }
        };

        const auto readCount = [&]() {
            long long count = 0;
            readField(count);
            if (count < 0) {
                invalid("record count cannot be negative");
            }
            return count;
        };

        expect("AIRLINE_MAP_V1");
        expect("AIRPORTS");
        const long long airportCount = readCount();

        for (long long i = 0; i < airportCount; ++i) {
            expect("A");

            std::string name, iata;
            double x = 0.0, y = 0.0;
            readQuoted(name);
            readQuoted(iata);
            readField(x);
            readField(y);

            if (!std::isfinite(x) || !std::isfinite(y)) {
                invalid("airport coordinates must be finite");
            }
            loaded.CreateAirport(x, y, name, iata);
        }

        expect("FLIGHTS");
        const long long flightCount = readCount();

        for (long long i = 0; i < flightCount; ++i) {
            expect("F");

            std::string airport1, airport2, airlineName, airlineCode;
            int flightCodeNo = 0;
            double time = 0.0, cost = 0.0;

            readQuoted(airport1);
            readQuoted(airport2);
            readQuoted(airlineName);
            readQuoted(airlineCode);
            readField(flightCodeNo);
            readField(time);
            readField(cost);

            if (!std::isfinite(time) || !std::isfinite(cost)) {
                invalid("flight time and cost must be finite");
            }
            loaded.CreateFlight(airport1, airport2, time, cost,
                                Airline(airlineName, airlineCode), flightCodeNo);
        }

        expect("END");
        if (!in.eof()) {
            in >> std::ws;
        }
        if (in.bad() || !in.eof()) {
            invalid("unexpected data after END or a file read error");
        }

        // After the swap, loaded owns the old map and its destructor deletes it.
        Airports.swap(loaded.Airports);
        Flights.swap(loaded.Flights);
    }

    void SaveToFile(const std::string& filename) {
        // Validate before opening the file, since opening it truncates it.
        for (const Airport* airport : Airports) {
            if (!std::isfinite(airport->coordinates[0]) ||
                !std::isfinite(airport->coordinates[1])) {
                throw std::runtime_error("Cannot save non-finite airport coordinates");
            }
        }
        for (const Flight* flight : Flights) {
            if (!std::isfinite(flight->timeOfFlight) ||
                !std::isfinite(flight->costOfFlight)) {
                throw std::runtime_error("Cannot save non-finite flight time or cost");
            }
        }

        std::ofstream out(filename);
        if (!out) {
            throw std::runtime_error("Cannot open map file for writing: " + filename);
        }
        out.imbue(std::locale::classic());
        out << std::setprecision(std::numeric_limits<double>::max_digits10);

        out << "AIRLINE_MAP_V1\n";
        out << "AIRPORTS " << Airports.size() << '\n';
        for (const Airport* airport : Airports) {
            out << "A " << std::quoted(airport->name) << ' '
                << std::quoted(airport->IATAcode) << ' '
                << airport->coordinates[0] << ' '
                << airport->coordinates[1] << '\n';
        }

        out << "FLIGHTS " << Flights.size() << '\n';
        for (const Flight* flight : Flights) {
            out << "F " << std::quoted(flight->Airport1->IATAcode) << ' '
                << std::quoted(flight->Airport2->IATAcode) << ' '
                << std::quoted(flight->airline.AirlineName) << ' '
                << std::quoted(flight->airline.AirlineCode) << ' '
                << flight->flightCodeNo << ' '
                << flight->timeOfFlight << ' '
                << flight->costOfFlight << '\n';
        }

        out << "END\n";
        out.close();  // Check for failures during the final flush as well.
        if (!out) {
            throw std::runtime_error("Failed to write map file: " + filename);
        }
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
