#pragma once
#include "GameState.hpp"
#include <raylib.h>
#include <vector>

// One route an enemy walks, as a list of waypoints in MAP space
// (pixels of the 740x416 map image). First point = entrance, last = castle.
using WaypointPath = std::vector<Vector2>;

// One route per enemy entrance: Forest 1, Desert 2, Devil 3.
// An empty list means the map's data is not ready yet.
const std::vector<WaypointPath>& GetPaths(MapType map);

// Centers of the spots where towers can be built (MAP space).
const std::vector<Vector2>& GetTowerSlots(MapType map);