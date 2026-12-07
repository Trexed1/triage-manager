#ifndef INCIDENT_STORAGE_H
#define INCIDENT_STORAGE_H

#include "incident_desk.h"

#include <filesystem>

IncidentDesk loadIncidents(const std::filesystem::path& path);
void saveIncidents(const std::filesystem::path& path, const IncidentDesk& desk);

#endif
