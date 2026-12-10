#ifndef INCIDENT_STORAGE_H
#define INCIDENT_STORAGE_H

#include "incident_desk.h"
#include "network_map.h"

#include <filesystem>

IncidentDesk loadIncidents(const std::filesystem::path& path);
void saveIncidents(const std::filesystem::path& path, const IncidentDesk& desk);

// Reads the read-only network map. A missing file gives an empty map; a malformed file throws.
NetworkMap loadNetwork(const std::filesystem::path& path);

#endif
