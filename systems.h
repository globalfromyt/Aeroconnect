#ifndef SYSTEMS_H
#define SYSTEMS_H
#include <stdexcept>
#include <string>
#include <vector>
#include <iostream>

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