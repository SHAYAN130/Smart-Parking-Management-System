#ifndef PARKING_GRAPH_H
#define PARKING_GRAPH_H

#include <string>

class ParkingGraph
{
public:
    static const int MAX_ZONES = 6;

    ParkingGraph();
    int zoneCount() const;
    const std::string &zoneName(int zoneIndex) const;
    bool connectZones(int firstZone, int secondZone);
    int nearestAvailableZone(int startingZone,
                             const bool availableZones[MAX_ZONES]) const;

private:
    int zones;
    std::string names[MAX_ZONES];
    bool adjacency[MAX_ZONES][MAX_ZONES];
};

#endif
