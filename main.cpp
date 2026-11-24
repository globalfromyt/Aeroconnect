#include "systems.h"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <map>
#include <queue>
#include <sstream>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace {

const std::vector<Airline> Airlines = {
    Airline("Arcsec Airlines", "AR"),
    Airline("Royal Basavian Airlines", "RB"),
    Airline("Air Qessiet", "QS"),
    Airline("Intercontinental", "IN"),
    Airline("Grand Star Air Alliance", "GX"),
    Airline("Farthington", "FR"),
    Airline("Aero Thalassica", "TH"),
    Airline("Valerian Airways", "VL"),
    Airline("Crown Solari Air", "CS"),
    Airline("Air Kestrelia", "KE"),
    Airline("Trans-Meridian Lines", "TM"),
    Airline("Northwind Flag Carrier", "NW"),
    Airline("Aero Velocia", "VC"),
    Airline("Imperial Oakhaven Air", "IO"),
    Airline("Air Zephira", "ZP"),
    Airline("Boreal Skyways", "BS"),
    Airline("United Pelagic Air", "UP"),
    Airline("Caledon Express", "CD"),
    Airline("Aero Myrridia", "MY"),
    Airline("Royal Tethys Airlines", "RT"),
    Airline("Air Vespera", "VP"),
    Airline("Omni-Globe Aviation", "OG"),
    Airline("Suncrest Air Lines", "SC"),
    Airline("Davenport Airways", "DV"),
    Airline("Aero Halcyon", "HC"),
    Airline("Sovereign Maridiana", "SM"),
    Airline("Air Lumina", "LM"),
    Airline("Pacifica Crown Air", "PC"),
    Airline("Helios Star Lines", "HS"),
    Airline("Alderney Air", "AL"),
    Airline("Aero Cordelia", "CO"),
    Airline("Grand Levant Airlines", "GL"),
    Airline("Air Corvina", "CV"),
    Airline("Commonwealth Sky", "CW"),
    Airline("Silverthorne Airways", "ST"),
    Airline("Aero Borealis", "BO"),
    Airline("Royal Aragonia Air", "RA"),
    Airline("Air Solis", "SL"),
    Airline("Pan-Continental Air", "PA"),
    Airline("Westmarch Airways", "WM"),
    Airline("Aero Nyx", "NX"),
    Airline("Emerald Isles Air", "EI"),
    Airline("Air Orlovia", "OV"),
    Airline("Dominion Air Lines", "DA"),
    Airline("Highland Falcon Air", "HF"),
    Airline("Aero Galatea", "GT"),
    Airline("Republic Skyways", "RS"),
    Airline("Air Cassiopeia", "CA"),
    Airline("Maritime Star Air", "MS"),
    Airline("Kensington Airways", "KS"),
    Airline("Aero Selene", "SE"),
    Airline("Imperial Veridia", "IV"),
    Airline("Air Aquila", "AQ"),
    Airline("Trans-Oceanic Lines", "TO"),
    Airline("Brackenridge Air", "BR"),
    Airline("Aero Eos", "EO"),
    Airline("Grand Meridian Air", "GM"),
    Airline("Air Draconis", "DR"),
    Airline("Aurelian Skyways", "AU"),
    Airline("Northstar Flag Air", "NF"),
    Airline("Aero Lyra", "LR"),
    Airline("Royal Delphica Air", "RD"),
    Airline("Air Mirabilis", "MB"),
    Airline("Global Horizon Lines", "GH"),
    Airline("Pendleton Airways", "PD"),
    Airline("Aero Astraea", "AS"),
    Airline("Archipelago Air", "AP"),
    Airline("Air Nocturna", "NC"),
    Airline("Caspian Star Lines", "CZ"),
    Airline("Thornton Air", "TN"),
    Airline("Aero Caelum", "CL"),
    Airline("Sovereign Astral Air", "SA"),
    Airline("Air Vesperian", "VN"),
    Airline("Euro-Pacific Lines", "EP"),
    Airline("Whitaker Airways", "WK"),
    Airline("Aero Zephyrus", "ZR"),
    Airline("Coral Sea Air", "CR"),
    Airline("Air Solaris", "SR"),
    Airline("Continental Crown", "CC"),
    Airline("Fletcher Air Lines", "FL"),
    Airline("Aero Hyperion", "HP"),
    Airline("Royal Palatina Air", "RP"),
    Airline("Air Ignis", "IG"),
    Airline("Trans-Polar Airways", "TP"),
    Airline("Montague Air", "MQ"),
    Airline("Aero Thalassa", "TL"),
    Airline("Starlight Alliance", "LA"),
    Airline("Air Undine", "UD"),
    Airline("Great Southern Lines", "GS"),
    Airline("Bramwell Airways", "BW"),
    Airline("Aero Aether", "AE"),
    Airline("Imperial Nereid Air", "NR"),
    Airline("Air Sylvana", "SV"),
    Airline("Worldspan Flag Air", "WS"),
    Airline("Redwood Air Lines", "RW"),
    Airline("Aero Ignatia", "IT"),
    Airline("Grand Aurora Air", "GA"),
    Airline("Air Perseus", "PS"),
    Airline("Allied Sky Alliance", "AA"),
    Airline("Halstead Airways", "HT")
};

enum class State { LOAD, PLAY };
struct Cancelled {};
struct InputEnded {};

std::string Upper(std::string text) {
    for (char& ch : text)
        if (ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 'a' + 'A');
    return text;
}

bool Letters(const std::string& text) {
    return std::all_of(text.begin(), text.end(), [](char c) { return c >= 'A' && c <= 'Z'; });
}

bool Digits(const std::string& text) {
    return std::all_of(text.begin(), text.end(), [](char c) { return c >= '0' && c <= '9'; });
}

std::string AirportCode(std::string code) {
    code = Upper(code);
    if (code.size() != 3 || !Letters(code))
        throw std::runtime_error("Airport code must be three letters");
    return code;
}

template <class T>
T Number(const std::string& text, const std::string& label) {
    std::istringstream input(text);
    input.imbue(std::locale::classic());
    T result{};
    if (!(input >> result) || !(input >> std::ws).eof() || !std::isfinite(result))
        throw std::runtime_error("Invalid " + label + ": " + text);
    return result;
}

std::string ReadLine(const char* prompt) {
    std::cout << prompt << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) throw InputEnded{};
    const auto first = line.find_first_not_of(" \t\r\n\v\f");
    if (first == std::string::npos) return {};
    return line.substr(first, line.find_last_not_of(" \t\r\n\v\f") - first + 1);
}

std::string Ask(const char* prompt) {
    auto answer = ReadLine(prompt);
    if (Upper(answer) == "CANCEL") throw Cancelled{};
    if (answer.empty()) throw std::runtime_error("A value is required");
    return answer;
}

std::vector<std::string> Arguments(const std::string& line) {
    std::istringstream in(line);
    std::vector<std::string> result;
    while ((in >> std::ws).peek() != std::char_traits<char>::eof()) {
        std::string token;
        const bool quoted = in.peek() == '"';
        if (!(in >> std::quoted(token)) || token.empty())
            throw std::runtime_error("Invalid command argument");
        if (quoted && in.peek() != std::char_traits<char>::eof() &&
            !std::isspace(static_cast<char>(in.peek()), std::locale::classic()))
            throw std::runtime_error("Separate command arguments with spaces");
        result.push_back(std::move(token));
    }
    return result;
}

// Map has no public graph accessor. Its lossless native serialization is the
// public interface for taking a read-only snapshot for routing and JSON export.
class ScratchDirectory {
public:
    ScratchDirectory() {
#ifdef _WIN32
        const char* setting = std::getenv("TEMP");
        if (!setting || !*setting) setting = std::getenv("TMP");
        const std::string base = setting && *setting ? setting : ".";
        const char separator = '\\';
#else
        const char* setting = std::getenv("TMPDIR");
        const std::string base = setting && *setting ? setting : "/tmp";
        const char separator = '/';
#endif
        std::random_device random;
        for (int attempt = 0; attempt < 32; ++attempt) {
            auto candidate = base + separator + "airline-map-" +
                             std::to_string(random()) + "-" + std::to_string(random());
            auto filename = candidate + separator + "snapshot";
#ifdef _WIN32
            const int result = ::_mkdir(candidate.c_str());
#else
            const int result = ::mkdir(candidate.c_str(), 0700);
#endif
            if (result == 0) {
                directory = std::move(candidate);
                snapshot = std::move(filename);
                return;
            }
            const int error = errno;
            if (error != EEXIST)
                throw std::runtime_error("Cannot create a temporary map directory: " +
                                         std::string(std::strerror(error)));
        }
        throw std::runtime_error("Cannot create a temporary map directory");
    }

    ~ScratchDirectory() {
        std::remove(snapshot.c_str());
#ifdef _WIN32
        ::_rmdir(directory.c_str());
#else
        ::rmdir(directory.c_str());
#endif
    }
    ScratchDirectory(const ScratchDirectory&) = delete;
    ScratchDirectory& operator=(const ScratchDirectory&) = delete;

    const std::string& File() const { return snapshot; }

private:
    std::string directory;
    std::string snapshot;
};

class Graph {
public:
    explicit Graph(Map& map) {
        ScratchDirectory temp;
        const auto& file = temp.File();
        map.SaveToFile(file);
        std::ifstream in(file);
        in.imbue(std::locale::classic());
        std::size_t count;
        Expect(in, "AIRLINE_MAP_V1");
        Expect(in, "AIRPORTS");
        if (!(in >> count)) BadSnapshot();
        for (std::size_t i = 0; i < count; ++i) {
            Expect(in, "A");
            std::string name, code;
            double x, y;
            if (!(in >> std::quoted(name) >> std::quoted(code) >> x >> y)) BadSnapshot();
            index.emplace(code, i);
            airports.push_back(std::make_unique<Airport>(x, y, name, code));
        }
        adjacent.resize(airports.size());
        Expect(in, "FLIGHTS");
        if (!(in >> count)) BadSnapshot();
        for (std::size_t i = 0; i < count; ++i) {
            Expect(in, "F");
            std::string from, to, airlineName, airlineCode;
            int number;
            double time, cost;
            if (!(in >> std::quoted(from) >> std::quoted(to) >> std::quoted(airlineName)
                     >> std::quoted(airlineCode) >> number >> time >> cost)) BadSnapshot();
            const auto a = index.at(from), b = index.at(to);
            flights.push_back(std::make_unique<Flight>(airports[a].get(), airports[b].get(),
                              time, cost, Airline(airlineName, airlineCode), number));
            adjacent[a].push_back({b, flights.back().get()});
            adjacent[b].push_back({a, flights.back().get()});
        }
        Expect(in, "END");
    }

    std::size_t FindAirport(const std::string& code) const {
        const auto found = index.find(code);
        if (found == index.end()) throw std::runtime_error("Airport not found: " + code);
        return found->second;
    }

    Route FindFastestRoute(std::size_t from, std::size_t to) const {
        return FindRoute(from, to, &Flight::timeOfFlight);
    }

    Route FindCheapestRoute(std::size_t from, std::size_t to) const {
        return FindRoute(from, to, &Flight::costOfFlight);
    }

    std::vector<std::unique_ptr<Airport>> airports;
    std::vector<std::unique_ptr<Flight>> flights;

private:
    std::map<std::string, std::size_t> index;
    std::vector<std::vector<std::pair<std::size_t, Flight*>>> adjacent;

    [[noreturn]] static void BadSnapshot() {
        throw std::runtime_error("Cannot read the current map snapshot");
    }

    static void Expect(std::istream& in, const char* expected) {
        std::string actual;
        if (!(in >> actual) || actual != expected) BadSnapshot();
    }

    Route FindRoute(std::size_t from, std::size_t to, double Flight::*weight) const {
        Route route(airports[from].get());
        if (from == to) return route;
        for (const auto& flight : flights)
            if (flight.get()->*weight < 0)
                throw std::runtime_error("Route weights cannot be negative");

        using Candidate = std::pair<long double, std::size_t>;
        std::priority_queue<Candidate, std::vector<Candidate>, std::greater<Candidate>> queue;
        std::vector<long double> distance(airports.size(), std::numeric_limits<long double>::infinity());
        std::vector<std::size_t> previous(airports.size());
        std::vector<Flight*> incoming(airports.size(), nullptr);
        distance[from] = 0;
        queue.emplace(0, from);
        while (!queue.empty()) {
            const auto current = queue.top().first;
            const auto airport = queue.top().second;
            queue.pop();
            if (current != distance[airport]) continue;
            if (airport == to) break;
            for (const auto& edge : adjacent[airport]) {
                const auto next = edge.first;
                auto* flight = edge.second;
                const auto candidate = current + flight->*weight;
                if (candidate >= distance[next]) continue;
                distance[next] = candidate;
                previous[next] = airport;
                incoming[next] = flight;
                queue.emplace(candidate, next);
            }
        }
        if (!incoming[to]) throw std::runtime_error("No route connects the specified airports");
        std::vector<Flight*> legs;
        for (auto airport = to; airport != from; airport = previous[airport])
            legs.push_back(incoming[airport]);
        for (auto leg = legs.rbegin(); leg != legs.rend(); ++leg) route.PushFlight(*leg);
        return route;
    }
};

// A dependency-free JSON reader. Numbers retain their original spelling so
// integer fields can be checked without rounding or truncation.
struct Json {
    enum class Type { Object, Array, String, Number, Other };
    Type type;
    std::string text;
    std::vector<Json> array;
    std::map<std::string, Json> object;

    explicit Json(Type type) : type(type) {}

    const Json* Lookup(std::initializer_list<const char*> names) const {
        for (const char* name : names) {
            const auto field = object.find(name);
            if (field != object.end()) return &field->second;
        }
        return nullptr;
    }

    const Json& Field(std::initializer_list<const char*> names) const {
        if (const auto* value = Lookup(names)) return *value;
        throw std::runtime_error(std::string("Missing JSON field: ") + *names.begin());
    }

    const Json& Require(Type expected) const {
        if (type != expected) throw std::runtime_error("Unexpected JSON field type");
        return *this;
    }

    const std::string& String() const { return Require(Type::String).text; }
    template <class T> T Numeric(const char* label) const {
        return Number<T>(Require(Type::Number).text, label);
    }
};

class JsonReader {
public:
    explicit JsonReader(const std::string& text) : input(text) {}

    Json Read() {
        auto result = Value(0);
        Space();
        if (pos != input.size()) Invalid();
        return result;
    }

private:
    const std::string& input;
    std::size_t pos = 0;

    [[noreturn]] void Invalid() const {
        throw std::runtime_error("Malformed JSON at byte " + std::to_string(pos + 1));
    }

    char Peek() const { return pos < input.size() ? input[pos] : '\0'; }
    bool Take(char token) {
        if (pos == input.size() || input[pos] != token) return false;
        ++pos;
        return true;
    }
    void Need(char token) { if (!Take(token)) Invalid(); }
    void Space() {
        while (Peek() == ' ' || Peek() == '\t' || Peek() == '\r' || Peek() == '\n') ++pos;
    }
    bool Digit() const { return Peek() >= '0' && Peek() <= '9'; }
    void ReadDigits() {
        if (!Digit()) Invalid();
        while (Digit()) ++pos;
    }
    void Literal(const char* expected) {
        for (; *expected; ++expected) Need(*expected);
    }

    Json Value(int depth) {
        if (depth > 64) Invalid();
        Space();
        if (Take('{')) {
            Json result(Json::Type::Object);
            Space();
            if (Take('}')) return result;
            do {
                Space();
                const auto name = String();
                Space();
                Need(':');
                if (!result.object.emplace(name, Value(depth + 1)).second) Invalid();
                Space();
            } while (Take(','));
            Need('}');
            return result;
        }
        if (Take('[')) {
            Json result(Json::Type::Array);
            Space();
            if (Take(']')) return result;
            do {
                result.array.push_back(Value(depth + 1));
                Space();
            } while (Take(','));
            Need(']');
            return result;
        }
        if (Peek() == '"') {
            Json result(Json::Type::String);
            result.text = String();
            return result;
        }
        if (Peek() == 't') { Literal("true"); return Json(Json::Type::Other); }
        if (Peek() == 'f') { Literal("false"); return Json(Json::Type::Other); }
        if (Peek() == 'n') { Literal("null"); return Json(Json::Type::Other); }
        const auto begin = pos;
        Take('-');
        if (!Take('0')) ReadDigits();
        if (Take('.')) ReadDigits();
        if (Take('e') || Take('E')) {
            if (!Take('+')) Take('-');
            ReadDigits();
        }
        Json result(Json::Type::Number);
        result.text = input.substr(begin, pos - begin);
        return result;
    }

    unsigned Hex() {
        unsigned value = 0;
        for (int i = 0; i < 4; ++i) {
            const char c = Peek();
            unsigned digit;
            if (c >= '0' && c <= '9') digit = c - '0';
            else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') digit = c - 'A' + 10;
            else Invalid();
            ++pos;
            value = value * 16 + digit;
        }
        return value;
    }

    static void AppendUtf8(std::string& out, unsigned value) {
        if (value <= 0x7f) {
            out += static_cast<char>(value);
        } else {
            int tail = value <= 0x7ff ? 1 : value <= 0xffff ? 2 : 3;
            const unsigned prefix = tail == 1 ? 0xc0 : tail == 2 ? 0xe0 : 0xf0;
            out += static_cast<char>(prefix | (value >> (tail * 6)));
            while (tail-- > 0)
                out += static_cast<char>(0x80 | ((value >> (tail * 6)) & 0x3f));
        }
    }

    std::string String() {
        Need('"');
        std::string out;
        while (!Take('"')) {
            if (static_cast<unsigned char>(Peek()) < 0x20) Invalid();
            const char c = input[pos++];
            if (c != '\\') { out += c; continue; }
            const char escape = Peek();
            if (!escape) Invalid();
            ++pos;
            switch (escape) {
                case '"': case '\\': case '/': out += escape; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'u': {
                    unsigned value = Hex();
                    if (value >= 0xd800 && value <= 0xdbff) {
                        Need('\\');
                        Need('u');
                        const auto low = Hex();
                        if (low < 0xdc00 || low > 0xdfff) Invalid();
                        value = 0x10000 + ((value - 0xd800) << 10) + (low - 0xdc00);
                    } else if (value >= 0xdc00 && value <= 0xdfff) {
                        Invalid();
                    }
                    AppendUtf8(out, value);
                    break;
                }
                default: Invalid();
            }
        }
        return out;
    }
};

const Airline* FindAirline(const std::string& code) {
    const auto it = std::find_if(Airlines.begin(), Airlines.end(),
        [&](const Airline& airline) { return airline.AirlineCode == code; });
    return it == Airlines.end() ? nullptr : &*it;
}

void CheckFlight(double time, double cost, int number) {
    if (time < 0 || cost < 0) throw std::runtime_error("Flight time and cost cannot be negative");
    if (number < 0 || number > 999) throw std::runtime_error("Flight number must be between 0 and 999");
}

std::string FlightCode(const std::string& airline, int number) {
    std::ostringstream code;
    code << airline << std::setfill('0') << std::setw(3) << number;
    return code.str();
}

void PrintRoute(Route& route) {
    std::cout << route.Airports.front()->IATAcode;
    for (std::size_t i = 0; i < route.Flights.size(); ++i) {
        const auto& flight = *route.Flights[i];
        std::cout << " -> " << FlightCode(flight.airline.AirlineCode, flight.flightCodeNo)
                  << " -> " << route.Airports[i + 1]->IATAcode;
    }
    std::cout << "\nTotal flight time: " << route.GetTotalFlightTime()
              << "\nTotal cost: " << route.GetTotalCost() << '\n';
}

std::unique_ptr<Map> LoadMap(const std::string& filename) {
    auto map = std::make_unique<Map>();
    std::ifstream file(filename, std::ios::binary);
    if (!file) throw std::runtime_error("Cannot open map file for reading: " + filename);
    std::string contents;
    char buffer[4096];
    while (file.read(buffer, sizeof buffer)) contents.append(buffer, sizeof buffer);
    if (file.bad() || !file.eof()) throw std::runtime_error("Cannot read map file: " + filename);
    contents.append(buffer, static_cast<std::size_t>(file.gcount()));
    if (contents.compare(0, 3, "\xef\xbb\xbf") == 0) contents.erase(0, 3);
    const auto first = contents.find_first_not_of(" \t\r\n");
    if (first != std::string::npos && contents.compare(first, 14, "AIRLINE_MAP_V1") == 0) {
        map->LoadFromFile(filename);
        return map;
    }

    const auto root = JsonReader(contents).Read();
    for (const auto& airport : root.Field({"airports", "Airports"}).Require(Json::Type::Array).array) {
        const auto& name = airport.Field({"name"}).String();
        const auto code = AirportCode(airport.Field({"iata", "IATAcode", "code"}).String());
        double x, y;
        if (const auto* coordinates = airport.Lookup({"coordinates"})) {
            const auto& xy = coordinates->Require(Json::Type::Array).array;
            if (xy.size() != 2) throw std::runtime_error("Expected two airport coordinates");
            x = xy[0].Numeric<double>("X coordinate");
            y = xy[1].Numeric<double>("Y coordinate");
        } else {
            x = airport.Field({"x", "X"}).Numeric<double>("X coordinate");
            y = airport.Field({"y", "Y"}).Numeric<double>("Y coordinate");
        }
        if (name.empty()) throw std::runtime_error("Airport name cannot be empty");
        map->CreateAirport(x, y, name, code);
    }
    for (const auto& flight : root.Field({"flights", "Flights"}).Require(Json::Type::Array).array) {
        const auto from = AirportCode(flight.Field({"airport1", "Airport1", "from"}).String());
        const auto to = AirportCode(flight.Field({"airport2", "Airport2", "to"}).String());
        const double time = flight.Field({"time", "timeOfFlight"}).Numeric<double>("flight time");
        const double cost = flight.Field({"cost", "costOfFlight"}).Numeric<double>("flight cost");
        const int number = flight.Field({"flightCodeNo", "flightNumber"}).Numeric<int>("flight number");
        const auto* airline = flight.Lookup({"airline"});
        const auto& fields = airline && airline->type == Json::Type::Object ? *airline : flight;
        const auto code = Upper(airline && airline->type == Json::Type::String
            ? airline->String() : fields.Field({"airlineCode", "AirlineCode", "code"}).String());
        if (code.size() != 2 || !Letters(code)) throw std::runtime_error("Invalid airline code: " + code);
        const auto* name = fields.Lookup({"airlineName", "AirlineName", "name"});
        const auto* known = FindAirline(code);
        CheckFlight(time, cost, number);
        map->CreateFlight(from, to, time, cost, Airline(name ? name->String() :
                          (known ? known->AirlineName : code), code), number);
    }
    return map;
}

void WriteJsonString(std::ostream& out, const std::string& text) {
    const char* hex = "0123456789abcdef";
    out << '"';
    for (unsigned char c : text) {
        if (c == '"' || c == '\\') out << '\\' << static_cast<char>(c);
        else if (c < 0x20) out << "\\u00" << hex[c >> 4] << hex[c & 0xf];
        else out << static_cast<char>(c);
    }
    out << '"';
}

void SaveMap(Map& map, const std::string& filename) {
    const auto lastSlash = filename.find_last_of("/\\");
    const auto basename = lastSlash == std::string::npos ? 0 : lastSlash + 1;
    const bool json = filename.size() - basename > 5 &&
                      Upper(filename.substr(filename.size() - 5)) == ".JSON";
    if (!json) {
        map.SaveToFile(filename);
        return;
    }
    const Graph graph(map);
    std::ofstream out(filename);
    if (!out) throw std::runtime_error("Cannot open map file for writing: " + filename);
    out.imbue(std::locale::classic());
    out << std::setprecision(std::numeric_limits<double>::max_digits10);
    out << "{\n  \"airports\": [";
    const char* separator = "\n";
    for (const auto& airport : graph.airports) {
        out << separator << "    {\"name\": ";
        WriteJsonString(out, airport->name);
        out << ", \"iata\": ";
        WriteJsonString(out, airport->IATAcode);
        out << ", \"x\": " << airport->coordinates[0] << ", \"y\": " << airport->coordinates[1] << '}';
        separator = ",\n";
    }
    out << "\n  ],\n  \"flights\": [";
    separator = "\n";
    for (const auto& flight : graph.flights) {
        out << separator << "    {\"airport1\": ";
        WriteJsonString(out, flight->Airport1->IATAcode);
        out << ", \"airport2\": ";
        WriteJsonString(out, flight->Airport2->IATAcode);
        out << ", \"airlineCode\": ";
        WriteJsonString(out, flight->airline.AirlineCode);
        out << ", \"airlineName\": ";
        WriteJsonString(out, flight->airline.AirlineName);
        out << ", \"flightCodeNo\": " << flight->flightCodeNo
            << ", \"time\": " << flight->timeOfFlight << ", \"cost\": " << flight->costOfFlight << '}';
        separator = ",\n";
    }
    out << "\n  ]\n}\n";
    out.close();
    if (!out) throw std::runtime_error("Failed to write map file: " + filename);
}

void Create(Map& map, const std::string& kind) {
    if (kind == "AIRPORT") {
        const double x = Number<double>(Ask("X coordinate: "), "X coordinate");
        const double y = Number<double>(Ask("Y coordinate: "), "Y coordinate");
        const auto name = Ask("Airport name: ");
        const auto code = AirportCode(Ask("Airport IATA code: "));
        map.CreateAirport(x, y, name, code);
        std::cout << "Created airport " << code << '\n';
    } else if (kind == "FLIGHT") {
        const auto from = AirportCode(Ask("First airport IATA code: "));
        const auto to = AirportCode(Ask("Second airport IATA code: "));
        const double time = Number<double>(Ask("Flight time: "), "flight time");
        const double cost = Number<double>(Ask("Flight cost: "), "flight cost");
        const auto code = Upper(Ask("Airline code: "));
        const int number = Number<int>(Ask("Flight number (0-999): "), "flight number");
        const auto* airline = FindAirline(code);
        if (!airline) throw std::runtime_error("Unknown airline code: " + code);
        CheckFlight(time, cost, number);
        map.CreateFlight(from, to, time, cost, *airline, number);
        std::cout << "Created flight " << FlightCode(code, number) << '\n';
    } else {
        throw std::runtime_error("Usage: CREATE <Airport|Flight>");
    }
}

void Delete(Map& map, const std::string& code) {
    if (code.size() == 3 && Letters(code)) {
        map.DeleteAirport(code);
    } else if (code.size() == 5 && Letters(code.substr(0, 2)) && Digits(code.substr(2))) {
        // The Map API concatenates the carrier and an unpadded integer.
        map.DeleteFlight(code.substr(0, 2) + std::to_string(std::stoi(code.substr(2))));
    } else {
        throw std::runtime_error("Expected a three-letter airport code or a flight code (e.g. AR123)");
    }
    std::cout << "Deleted " << code << '\n';
}

State Play(Map& map) {
    const auto args = Arguments(ReadLine("\nPLAY> "));
    if (args.empty()) return State::PLAY;
    const auto command = Upper(args[0]);
    const auto require = [&](std::size_t size, const std::string& usage) {
        if (args.size() != size) throw std::runtime_error(std::string("Usage: ") + usage);
    };
    if (command == "EXIT") {
        require(1, "EXIT");
        return State::LOAD;
    }
    if (command == "CANCEL" && args.size() == 1) throw Cancelled{};
    if (command == "CREATE") {
        require(2, "CREATE <Airport|Flight>");
        Create(map, Upper(args[1]));
    } else if (command == "DELETE") {
        require(2, "DELETE <code>");
        Delete(map, Upper(args[1]));
    } else if (command == "FASTESTROUTE" || command == "CHEAPESTROUTE") {
        require(3, command + " <airport1code> <airport2code>");
        const Graph graph(map);
        const auto from = graph.FindAirport(AirportCode(args[1]));
        const auto to = graph.FindAirport(AirportCode(args[2]));
        auto route = command == "FASTESTROUTE" ? graph.FindFastestRoute(from, to) :
                                                graph.FindCheapestRoute(from, to);
        PrintRoute(route);
    } else if (command == "INFO") {
        if (args.size() == 1) map.PrintInfo();
        else {
            require(2, "INFO [code]");
            const auto code = Upper(args[1]);
            map.PrintInfo(code.size() == 3 && Letters(code) ? code : args[1]);
        }
    } else if (command == "SAVE") {
        require(2, "SAVE <filename>");
        SaveMap(map, args[1]);
        std::cout << "Saved map to " << args[1] << '\n';
    } else {
        throw std::runtime_error("Unknown command: " + args[0]);
    }
    return State::PLAY;
}

State Load(std::unique_ptr<Map>& map) {
    const auto choice = Upper(ReadLine("\nLOAD> Load a JSON file (JSON/1) or generate a random map (RANDOM/2): "));
    if (choice == "JSON" || choice == "1") {
        for (;;) {
            try {
                auto filename = Ask("Map filename (or CANCEL): ");
                if (filename.front() == '"') {
                    const auto paths = Arguments(filename);
                    if (paths.size() != 1) throw std::runtime_error("Enter one filename");
                    filename = paths.front();
                }
                map = LoadMap(filename);
                std::cout << "Loaded map from " << filename << '\n';
                return State::PLAY;
            } catch (const std::exception& e) {
                std::cout << e.what() << '\n';
            }
        }
    }
    if (choice == "RANDOM" || choice == "2") {
        for (;;) {
            int size;
            try {
                size = Number<int>(Ask("Number of airports (10-100, or CANCEL): "), "map size");
                if (size < 10 || size > 100)
                    throw std::runtime_error("Map size must be between 10 and 100");
            } catch (const std::exception& e) {
                std::cout << e.what() << '\n';
                continue;
            }
            auto generated = std::make_unique<Map>();
            generated->GenerateRandom(size, Airlines);
            map = std::move(generated);
            std::cout << "Generated a map with " << size << " airports\n";
            return State::PLAY;
        }
    }
    std::cout << "Choose JSON or RANDOM\n";
    return State::LOAD;
}
}  // namespace

int main() {
    auto state = State::LOAD;
    std::unique_ptr<Map> map;
    for (;;) {
        try {
            if (state == State::LOAD) {
                state = Load(map);
                if (state == State::PLAY)
                    std::cout << "Commands: CREATE, DELETE, FASTESTROUTE, CHEAPESTROUTE, INFO, SAVE, EXIT\n";
            } else {
                state = Play(*map);
                if (state == State::LOAD) map.reset();
            }
        } catch (const Cancelled&) {
            std::cout << "Cancelled\n";
        } catch (const InputEnded&) {
            std::cout << '\n';
            return 0;
        } catch (const std::exception& e) {
            std::cout << e.what() << '\n';
        }
    }
}
