#ifndef TRAIN_REGISTRY_H
#define TRAIN_REGISTRY_H

#include <iostream>
#include <string>
#include <fstream>
#include <cstring>

using namespace std;

// ============================================
// UTILITY FUNCTIONS
// ============================================
inline int maxValue(int a, int b) {
    return (a > b) ? a : b;
}

inline int minValue(int a, int b) {
    return (a < b) ? a : b;
}

// ============================================
// ANSI COLOR CODES
// ============================================
const string RESET = "\033[0m";
const string RED = "\033[31m";
const string GREEN = "\033[32m";
const string YELLOW = "\033[33m";
const string BLUE = "\033[34m";
const string CYAN = "\033[36m";
const string MAGENTA = "\033[35m";
const string WHITE = "\033[37m";

// ============================================
// MODULE 2: COACH MANAGEMENT (Doubly Linked List)
// ============================================
struct CoachNode {
    string coachID;
    string coachClass;
    CoachNode* next;
    CoachNode* prev;

    CoachNode(string id, string cClass)
        : coachID(id), coachClass(cClass), next(nullptr), prev(nullptr) {}
};

// ============================================
// MODULE 3: RAILWAY NETWORK (Graph)
// ============================================
struct RouteNode {
    string destStationID;
    int distance;
    int travelTime;
    RouteNode* next;

    RouteNode(string dest, int dist, int time)
        : destStationID(dest), distance(dist), travelTime(time), next(nullptr) {}
};

struct Station {
    string stationID;
    string stationName;
    RouteNode* routes;

    Station() : stationID(""), stationName(""), routes(nullptr) {}
};

// ============================================
// MODULE 4: SEATING CHART (Hash Table + BST)
// ============================================
struct SeatBSTNode {
    int seatNumber;
    bool isBooked;
    SeatBSTNode* left;
    SeatBSTNode* right;

    SeatBSTNode(int seat, bool booked = false)
        : seatNumber(seat), isBooked(booked), left(nullptr), right(nullptr) {}
};

struct SeatHashNode {
    int seatNumber;
    bool isBooked;
    SeatHashNode* next;

    SeatHashNode(int seat, bool booked = false)
        : seatNumber(seat), isBooked(booked), next(nullptr) {}
};

const int HASH_TABLE_SIZE = 100;
const int MAX_TOTAL_SEATS = 10000;
const int SEAT_BST_STACK_MAX = 10000;

// ============================================
// MODULE 5: OPERATION LOGGING (Stack)
// ============================================
namespace LogOp {
const string TRAIN_REGISTERED = "TRAIN_REGISTERED";
const string TRAIN_REGISTER_FAILED = "TRAIN_REGISTER_FAILED";
const string TRAIN_DECOMMISSIONED = "TRAIN_DECOMMISSIONED";
const string TRAIN_DECOMMISSION_FAILED = "TRAIN_DECOMMISSION_FAILED";
const string COACH_ADDED_FRONT = "COACH_ADDED_FRONT";
const string COACH_ADDED_END = "COACH_ADDED_END";
const string COACH_ADDED_POS = "COACH_ADDED_POS";
const string COACH_ADD_FAILED = "COACH_ADD_FAILED";
const string COACH_REMOVED = "COACH_REMOVED";
const string COACH_REMOVE_FAILED = "COACH_REMOVE_FAILED";
const string TRAIN_REVERSED = "TRAIN_REVERSED";
const string STATION_ADDED = "STATION_ADDED";
const string STATION_ADD_FAILED = "STATION_ADD_FAILED";
const string STATION_REMOVED = "STATION_REMOVED";
const string STATION_REMOVE_FAILED = "STATION_REMOVE_FAILED";
const string ROUTE_ADDED = "ROUTE_ADDED";
const string ROUTE_ADD_FAILED = "ROUTE_ADD_FAILED";
const string ROUTE_REMOVED = "ROUTE_REMOVED";
const string ROUTE_REMOVE_FAILED = "ROUTE_REMOVE_FAILED";
const string SEATS_INITIALIZED = "SEATS_INITIALIZED";
const string SEATS_INIT_FAILED = "SEATS_INIT_FAILED";
const string SEAT_BOOKED = "SEAT_BOOKED";
const string SEAT_CANCELLED = "SEAT_CANCELLED";
const string SEAT_REMOVED = "SEAT_REMOVED";
}

struct LogEntry {
    string operation;
    string trainID;
    string coachID;
    int seatNumber;
    bool status;
    string detail;
    LogEntry* next;

    LogEntry(string op, string tID = "", string cID = "", int seat = -1, bool stat = true, string det = "")
        : operation(op), trainID(tID), coachID(cID), seatNumber(seat), status(stat), detail(det), next(nullptr) {}
};

struct TrainNode {
    string trainID;
    string trainName;
    int height;
    TrainNode* left;
    TrainNode* right;
    
    CoachNode* headCoach;
    CoachNode* tailCoach;

    TrainNode(string id, string name) 
        : trainID(id), trainName(name), height(1), left(nullptr), right(nullptr), headCoach(nullptr), tailCoach(nullptr) {}
};

// ============================================
// MODULE 1: TRAIN REGISTRY
// ============================================
class TrainRegistry {
private:
    // Module 1: Train Registry
    TrainNode* root;

    // Module 3: Railway Network
    Station* stations;
    int stationCount;

    // Module 4: Seating Chart
    SeatHashNode* seatHashTable[HASH_TABLE_SIZE];
    SeatBSTNode* seatBST;
    int totalSeatCount;

    // Module 5: Operation Logging
    LogEntry* logStack;
    bool suppressLogging;

    // ===== Module 1 Helpers =====
    int height(TrainNode* N);
    int getBalance(TrainNode* N);
    TrainNode* rightRotate(TrainNode* y);
    TrainNode* leftRotate(TrainNode* x);
    TrainNode* insertNode(TrainNode* node, string id, string name, bool& success);
    TrainNode* minValueNode(TrainNode* node);
    TrainNode* removeNode(TrainNode* root, string id, bool& success);
    TrainNode* searchNode(TrainNode* root, string id);

    void inOrder(TrainNode* root);
    void freeMemory(TrainNode* root);
    int countCoaches(CoachNode* head);
    void freeCoaches(CoachNode* head);

    // ===== Module 3 Helpers =====
    int findStationIndex(string stationID);

    // ===== Module 4 Helpers =====
    int hashFunction(int seatNumber);
    SeatBSTNode* insertSeatBST(SeatBSTNode* node, int seatNumber, bool isBooked);
    SeatBSTNode* searchSeatBST(SeatBSTNode* node, int seatNumber);
    SeatBSTNode* minSeatNode(SeatBSTNode* node);
    SeatBSTNode* deleteSeatBST(SeatBSTNode* node, int seatNumber, bool& deleted);
    bool deleteSeatFromHash(int seatNumber, bool& wasBooked);
    void updateSeatBSTStatus(int seatNumber, bool isBooked);
    void inOrderSeats(SeatBSTNode* node);
    void freeSeatBST(SeatBSTNode* node);
    void clearSeatStorage();

    int getEdgeWeight(int fromIdx, const string& toStationID, bool byDistance);
    void clearStationStorage();
    void countTrainNodes(TrainNode* node, int& count);
    void saveTrainNodes(ofstream& outFile, TrainNode* node);
    void saveTrainTreeShape(ofstream& outFile, TrainNode* node);
    void saveSeatTreeShape(ofstream& outFile, SeatBSTNode* node);

    // ===== Module 5 Helpers =====
    void pushLog(string operation, string trainID = "", string coachID = "", int seatNumber = -1, bool status = true, string detail = "");

public:
    TrainRegistry();
    ~TrainRegistry();

    // MODULE 1: Train Registry
    void registerTrain(string id, string name);
    void decommissionTrain(string id);
    TrainNode* findTrain(string id);
    void displayRegistry();

    // MODULE 2: Coach Management
    void addCoachAtFront(string tID, string cID, string cClass);
    void addCoachAtEnd(string tID, string cID, string cClass);
    void addCoachAtPosition(string tID, int position, string cID, string cClass);
    void removeCoach(string tID, string cID);
    void reverseTrain(string tID);
    void displayTrainCoaches(string tID, bool forward = true);
    int getCoachCount(string tID);

    // MODULE 3: Railway Network
    void addStation(string stationID, string stationName);
    void removeStation(string stationID);
    void addRoute(string fromStation, string toStation, int distance);
    void addRoute(string fromStation, string toStation, int distance, int travelTime);
    void removeRoute(string fromStation, string toStation);
    void findShortestPath(string fromStation, string toStation, bool byDistance = true);
    void displayNetwork();

    // MODULE 4: Seating Chart
    void initializeSeats(int totalSeats);
    void bookSeat(int seatNumber);
    void cancelSeat(int seatNumber);
    void removeSeat(int seatNumber);
    void checkSeatStatus(int seatNumber);
    void displayAvailableSeats();
    void displayBookedSeats();
    void displayAllSeats();

    // MODULE 5: Operation Logging
    void displayOperationLog();
    void validateLogConsistency();
    void clearLog();
    void saveLogToFile(string filename);
    void saveSystemState(string filename);
    bool loadSystemState(string filename);
    void saveTrainTreeToFile(string filename);
    void saveSeatTreeToFile(string filename);
};

#endif
