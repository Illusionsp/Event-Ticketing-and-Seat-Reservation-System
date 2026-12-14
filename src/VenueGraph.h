#ifndef VENUEGRAPH_H
#define VENUEGRAPH_H

#include <string>
#include <vector>
#include <queue>
#include <limits>
#include <utility>
#include <functional>
#include <algorithm>

struct VenueEdge {
    int destination;
    int distance;
};

class VenueGraph {
private:
    std::vector<std::string> locationNames;
    std::vector<std::vector<VenueEdge>> adjacencyList;

    std::vector<int> buildPath(const std::vector<int>& parent, int start, int end) const {
        std::vector<int> path;
        for (int location = end; location != -1; location = parent[location]) {
            path.push_back(location);
        }
        std::reverse(path.begin(), path.end());
        if (path.empty() || path[0] != start) return std::vector<int>();
        return path;
    }

public:
    VenueGraph() {}

    ~VenueGraph() {
        clear();
    }

    int addLocation(const std::string& name) {
        locationNames.push_back(name);
        adjacencyList.push_back(std::vector<VenueEdge>());
        return static_cast<int>(locationNames.size()) - 1;
    }

    bool addEdge(int first, int second, int distance) {
        if (!isValidLocation(first) || !isValidLocation(second) || distance <= 0) return false;
        adjacencyList[first].push_back(VenueEdge{second, distance});
        adjacencyList[second].push_back(VenueEdge{first, distance});
        return true;
    }

    bool isValidLocation(int index) const {
        return index >= 0 && index < static_cast<int>(locationNames.size());
    }

    int getLocationCount() const { return static_cast<int>(locationNames.size()); }

    std::string getLocationName(int index) const {
        if (!isValidLocation(index)) return "?";
        return locationNames[index];
    }

    int edgeDistance(int first, int second) const {
        if (!isValidLocation(first)) return -1;
        for (const VenueEdge& edge : adjacencyList[first]) {
            if (edge.destination == second) return edge.distance;
        }
        return -1;
    }

    int pathDistance(const std::vector<int>& path) const {
        int total = 0;
        for (size_t index = 1; index < path.size(); index++) {
            total += edgeDistance(path[index - 1], path[index]);
        }
        return total;
    }

    std::vector<int> bfsPath(int start, int end) const {
        if (!isValidLocation(start) || !isValidLocation(end)) return std::vector<int>();
        int count = getLocationCount();
        std::vector<bool> visited(count, false);
        std::vector<int> parent(count, -1);
        std::queue<int> frontier;
        visited[start] = true;
        frontier.push(start);
        while (!frontier.empty()) {
            int current = frontier.front();
            frontier.pop();
            if (current == end) break;
            for (const VenueEdge& edge : adjacencyList[current]) {
                if (visited[edge.destination]) continue;
                visited[edge.destination] = true;
                parent[edge.destination] = current;
                frontier.push(edge.destination);
            }
        }
        if (!visited[end]) return std::vector<int>();
        return buildPath(parent, start, end);
    }

    std::vector<int> dijkstraPath(int start, int end, int& totalDistance) const {
        totalDistance = -1;
        if (!isValidLocation(start) || !isValidLocation(end)) return std::vector<int>();
        const int INFINITE = std::numeric_limits<int>::max();
        std::vector<int> distance(getLocationCount(), INFINITE);
        std::vector<int> parent(getLocationCount(), -1);
        typedef std::pair<int, int> DistanceAndLocation;
        std::priority_queue<DistanceAndLocation, std::vector<DistanceAndLocation>,
                            std::greater<DistanceAndLocation>> minHeap;
        distance[start] = 0;
        minHeap.push(DistanceAndLocation(0, start));
        while (!minHeap.empty()) {
            DistanceAndLocation top = minHeap.top();
            minHeap.pop();
            int current = top.second;
            if (top.first > distance[current]) continue;
            for (const VenueEdge& edge : adjacencyList[current]) {
                int newDistance = distance[current] + edge.distance;
                if (newDistance >= distance[edge.destination]) continue;
                distance[edge.destination] = newDistance;
                parent[edge.destination] = current;
                minHeap.push(DistanceAndLocation(newDistance, edge.destination));
            }
        }
        if (distance[end] == INFINITE) return std::vector<int>();
        totalDistance = distance[end];
        return buildPath(parent, start, end);
    }

    void loadDefaultVenue() {
        clear();
        int parking = addLocation("Parking");
        int entrance = addLocation("Main Entrance");
        int ticketBooth = addLocation("Ticket Booth");
        int lobby = addLocation("Lobby");
        int mainHall = addLocation("Main Hall");
        int conferenceRoom = addLocation("Conference Room");
        int vipLounge = addLocation("VIP Lounge");
        int foodCourt = addLocation("Food Court");
        int restrooms = addLocation("Restrooms");
        int emergencyExit = addLocation("Emergency Exit");
        addEdge(parking, entrance, 50);
        addEdge(parking, emergencyExit, 120);
        addEdge(entrance, ticketBooth, 20);
        addEdge(entrance, lobby, 30);
        addEdge(ticketBooth, lobby, 15);
        addEdge(lobby, mainHall, 40);
        addEdge(lobby, conferenceRoom, 35);
        addEdge(lobby, foodCourt, 25);
        addEdge(foodCourt, restrooms, 10);
        addEdge(foodCourt, mainHall, 60);
        addEdge(restrooms, conferenceRoom, 30);
        addEdge(mainHall, vipLounge, 15);
        addEdge(mainHall, emergencyExit, 20);
        addEdge(conferenceRoom, vipLounge, 70);
    }

    void clear() {
        locationNames.clear();
        adjacencyList.clear();
    }
};

#endif
