#ifndef NETWORK_GRAPH_H
#define NETWORK_GRAPH_H

#include "DeviceList.h"

class NetworkGraph {
    static const int MAX_DEVICES = 50;
    int deviceIds[MAX_DEVICES]; // 0 means the slot is unused; IDs need not be consecutive.
    bool edges[MAX_DEVICES][MAX_DEVICES];

    int slot(int id) {
        for (int i = 0; i < MAX_DEVICES; i++)
            if (deviceIds[i] == id) return i;
        return -1;
    }

    bool isolated(DeviceList& devices, int id) {
        Node* node = devices.search(id);
        return node != nullptr && node->device.status == "Isolated";
    }

public:
    bool hasConnection(int id) {
        int index = slot(id);
        if (index == -1) return false;
        for (int i = 0; i < MAX_DEVICES; i++) if (edges[index][i]) return true;
        return false;
    }
    int connectedCount(DeviceList& devices) {
        int total = 0;
        for (int i = 0; i < MAX_DEVICES; i++) {
            if (deviceIds[i] == 0 || isolated(devices, deviceIds[i])) continue;
            for (int j = 0; j < MAX_DEVICES; j++) {
                if (edges[i][j] && !isolated(devices, deviceIds[j])) { total++; break; }
            }
        }
        return total;
    }
    NetworkGraph() {
        for (int i = 0; i < MAX_DEVICES; i++) {
            deviceIds[i] = 0;
            for (int j = 0; j < MAX_DEVICES; j++) edges[i][j] = false;
        }
    }

    bool addDevice(int id) {
        if (slot(id) != -1) return false;
        for (int i = 0; i < MAX_DEVICES; i++) {
            if (deviceIds[i] == 0) {
                deviceIds[i] = id;
                return true;
            }
        }
        return false;
    }

    void removeDevice(int id) {
        int index = slot(id);
        if (index == -1) return;
        for (int i = 0; i < MAX_DEVICES; i++) {
            edges[index][i] = false;
            edges[i][index] = false;
        }
        deviceIds[index] = 0;
    }

    std::string connection(DeviceList& devices, const std::string& command, int first, int second) {
        int a = slot(first), b = slot(second);
        if (a == -1 || b == -1) return "ERROR|Both devices must be registered.";
        if (a == b) return "ERROR|Choose two different devices.";
        if (command == "REMOVE_CONNECTION") {
            if (!edges[a][b]) return "ERROR|Connection does not exist.";
            edges[a][b] = edges[b][a] = false;
            return "OK|Connection removed.";
        }
        bool blocked = isolated(devices, first) || isolated(devices, second);
        if (command == "CHECK_CONNECTION")
            return edges[a][b] && !blocked ? "OK|YES" : "OK|NO";
        if (blocked) return "ERROR|Isolated devices cannot communicate or create connections.";
        if (edges[a][b]) return "ERROR|Connection already exists.";
        edges[a][b] = edges[b][a] = true;
        return "OK|Connection added.";
    }

    std::string neighbors(DeviceList& devices, int id) {
        int index = slot(id);
        if (index == -1) return "ERROR|Device not found.";
        std::string result = "OK|NEIGHBORS";
        if (isolated(devices, id)) return result;
        for (int i = 0; i < MAX_DEVICES; i++)
            if (edges[index][i] && !isolated(devices, deviceIds[i]))
                result += "|" + std::to_string(deviceIds[i]);
        return result;
    }

    std::string propagate(DeviceList& devices, int id) {
        int index = slot(id);
        if (index == -1) return "ERROR|Device not found.";
        if (isolated(devices, id)) return "ERROR|An isolated device cannot spread a threat.";
        // One simulated step: infect the source and its immediate active neighbors.
        devices.search(id)->device.status = "Infected";
        int changed = 0;
        for (int i = 0; i < MAX_DEVICES; i++) {
            if (edges[index][i] && !isolated(devices, deviceIds[i])) {
                Node* node = devices.search(deviceIds[i]);
                if (node->device.status != "Infected") changed++;
                node->device.status = "Infected";
            }
        }
        return "OK|Source infected; newly infected neighbors: " + std::to_string(changed);
    }

    std::string connections(DeviceList& devices) {
        std::string result = "OK|CONNECTIONS";
        for (int i = 0; i < MAX_DEVICES; i++)
            for (int j = i + 1; j < MAX_DEVICES; j++)
                if (edges[i][j]) {
                    bool blocked = isolated(devices, deviceIds[i]) || isolated(devices, deviceIds[j]);
                    result += "|" + std::to_string(deviceIds[i]) + "|" + std::to_string(deviceIds[j]);
                    result += blocked ? "|BLOCKED" : "|ACTIVE";
                }
        return result;
    }

    std::string snapshot(DeviceList& devices) {
        int count = 0;
        for (int i = 0; i < MAX_DEVICES; i++) if (deviceIds[i] != 0) count++;
        std::string result = "OK|NETWORK|" + std::to_string(count);
        for (int i = 0; i < MAX_DEVICES; i++) {
            if (deviceIds[i] != 0) {
                Node* node = devices.search(deviceIds[i]);
                result += "|" + std::to_string(deviceIds[i]) + "|" + node->device.name + "|" + node->device.status;
            }
        }
        // Include every configured edge, marking blocked ones for the renderer.
        std::string links = connections(devices);
        return result + "|" + links.substr(3);
    }
};
#endif
