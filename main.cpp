#include "systems.h"
#include <vector>

int main() {
std::vector<Airline> Airlines = {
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


    return 0;
}
/*
State machine: starts in LOAD state, also has PLAY state
LOAD state behavior
- Ask the user if they would like to load a map from a json file or generate a random map
- - if the user chooses json, ask for a file name
- - - keep requesting a file name until either a valid file name is given (transition to PLAY state) or the user chooses to CANCEL (restart LOAD state)
- - if random, ask for a set size (10 - 100). use the generateRandom function with the vector Airlines and transition to PLAY state
- - otherwise, start over from LOAD state

PLAY state behavior
- multiple commands are available to the user: CREATE, DELETE, FASTESTROUTE, CHEAPESTROUTE, INFO, SAVE, EXIT. each function may have 0 or multiple parameters marked as <param> and ?<param> for optional parameters. If an invalid command is entered, or CANCEL is called at any time, return to PLAY state
- - CREATE <"Airport"/"Flight">: 
- - - if the user calls CREATE Airport, prompt the user for all 4 parameters of the CreateAirport method and then call it.
- - - if the user calls CREATE Flight, prompt the user for all 6 parameters of the CreateFlight method (using the IATA code as text for airports and the AirlineCode as text for the airline), then calls it.

- - DELETE <code>
- - - Check if the code is an airport IATA code or a 2-letter-and-3-digit flight code. Then delete the corresponding airport or flight with the DeleteAirport or DeleteFlight methods.

- - FASTESTROUTE <airport1code> <airport2code>
- - - make sure both airports exist, then call FindFastestRoute() on them. if any error e arises, print out e.what() and return to PLAY. Otherwise, grab the returned Route object, and print the route.

*/