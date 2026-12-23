#include "DSA/ParkingGraph.h"

ParkingGraph::ParkingGraph() : zones(MAX_ZONES)
{
    const char *defaults[MAX_ZONES] = {
        "North", "South", "East", "West", "Central", "Overflow"};
    for (int i = 0; i < zones; ++i)
    {
        names[i] = defaults[i];
        for (int j = 0; j < zones; ++j)
            adjacency[i][j] = false;
    }

    connectZones(0, 1);
    connectZones(0, 2);
    connectZones(0, 4);
    connectZones(1, 3);
    connectZones(1, 4);
    connectZones(2, 3);
    connectZones(2, 4);
    connectZones(3, 5);
    connectZones(4, 5);
}

int ParkingGraph::zoneCount() const
{
    return zones;
}

const std::string &ParkingGraph::zoneName(int zoneIndex) const
{
    static const std::string invalidZone = "Unknown";
    if (zoneIndex < 0 || zoneIndex >= zones)
        return invalidZone;
    return names[zoneIndex];
}

bool ParkingGraph::connectZones(int firstZone, int secondZone)
{
    if (firstZone < 0 || firstZone >= zones ||
        secondZone < 0 || secondZone >= zones ||
        firstZone == secondZone)
        return false;

    adjacency[firstZone][secondZone] = true;
    adjacency[secondZone][firstZone] = true;
    return true;
}

int ParkingGraph::nearestAvailableZone(
    int startingZone, const bool availableZones[MAX_ZONES]) const
{
    if (startingZone < 0 || startingZone >= zones || availableZones == nullptr)
        return -1;

    bool visited[MAX_ZONES] = {};
    int queue[MAX_ZONES] = {};
    int head = 0;
    int tail = 0;
    queue[tail++] = startingZone;
    visited[startingZone] = true;

    while (head < tail)
    {
        int current = queue[head++];
        if (availableZones[current])
            return current;

        for (int adjacent = 0; adjacent < zones; ++adjacent)
        {
            if (adjacency[current][adjacent] && !visited[adjacent])
            {
                visited[adjacent] = true;
                queue[tail++] = adjacent;
            }
        }
    }
    return -1;
}
