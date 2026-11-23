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

    void AddAirport(const std::string& iata) {
        for (Airport* a : Airports)
            if (a->IATAcode == iata)
                throw std::runtime_error("Duplicate airport code");
        Airports.push_back(new Airport(iata));
    }

    void CreateFlight(const std::string& airport1, const std::string& airport2,
                      double time, double cost,
                      const Airline& airline, int flightCodeNo) {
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