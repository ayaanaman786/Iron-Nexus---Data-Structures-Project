#include "TrainRegistry.h"
#include <iomanip>

namespace {
const int GRAPH_INF = 2000000000;
}

// ============================================
// CONSTRUCTORS & DESTRUCTORS
// ============================================
TrainRegistry::TrainRegistry()
    : root(nullptr), stations(nullptr), stationCount(0), seatBST(nullptr), logStack(nullptr), totalSeatCount(0), suppressLogging(false) {
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        seatHashTable[i] = nullptr;
    }
}

TrainRegistry::~TrainRegistry() {
    freeMemory(root);
    clearStationStorage();
    clearSeatStorage();
    while (logStack) {
        LogEntry* temp = logStack;
        logStack = logStack->next;
        delete temp;
    }
}

// ============================================
// PRIVATE AVL TREE HELPER METHODS
// ============================================
int TrainRegistry::height(TrainNode* N) {
    if (N == nullptr) return 0;
    return N->height;
}

int TrainRegistry::getBalance(TrainNode* N) {
    if (N == nullptr) return 0;
    return height(N->left) - height(N->right);
}

TrainNode* TrainRegistry::rightRotate(TrainNode* y) {
    TrainNode* x = y->left;
    TrainNode* T2 = x->right;
    x->right = y;
    y->left = T2;
    y->height = 1 + maxValue(height(y->left), height(y->right));
    x->height = 1 + maxValue(height(x->left), height(x->right));
    return x;
}

TrainNode* TrainRegistry::leftRotate(TrainNode* x) {
    TrainNode* y = x->right;
    TrainNode* T2 = y->left;
    y->left = x;
    x->right = T2;
    x->height = 1 + maxValue(height(x->left), height(x->right));
    y->height = 1 + maxValue(height(y->left), height(y->right));
    return y;
}

TrainNode* TrainRegistry::insertNode(TrainNode* node, string id, string name, bool& success) {
    if (node == nullptr) {
        success = true;
        return new TrainNode(id, name);
    }
    if (id < node->trainID)
        node->left = insertNode(node->left, id, name, success);
    else if (id > node->trainID)
        node->right = insertNode(node->right, id, name, success);
    else {
        success = false;
        return node;
    }

    node->height = 1 + maxValue(height(node->left), height(node->right));
    int balance = getBalance(node);

    if (balance > 1 && id < node->left->trainID)
        return rightRotate(node);
    if (balance < -1 && id > node->right->trainID)
        return leftRotate(node);
    if (balance > 1 && id > node->left->trainID) {
        node->left = leftRotate(node->left);
        return rightRotate(node);
    }
    if (balance < -1 && id < node->right->trainID) {
        node->right = rightRotate(node->right);
        return leftRotate(node);
    }
    return node;
}

TrainNode* TrainRegistry::minValueNode(TrainNode* node) {
    TrainNode* current = node;
    while (current->left != nullptr)
        current = current->left;
    return current;
}

TrainNode* TrainRegistry::removeNode(TrainNode* root, string id, bool& success) {
    if (root == nullptr) {
        success = false;
        return root;
    }
    if (id < root->trainID)
        root->left = removeNode(root->left, id, success);
    else if (id > root->trainID)
        root->right = removeNode(root->right, id, success);
    else {
        success = true;
        if ((root->left == nullptr) || (root->right == nullptr)) {
            TrainNode* temp = root->left ? root->left : root->right;
            if (temp == nullptr) {
                temp = root;
                root = nullptr;
                freeCoaches(temp->headCoach);
                delete temp;
            } else {
                freeCoaches(root->headCoach);
                TrainNode* tempNode = root;
                root = temp;
                delete tempNode;
            }
        } else {
            TrainNode* temp = minValueNode(root->right);
            freeCoaches(root->headCoach);
            root->trainID = temp->trainID;
            root->trainName = temp->trainName;
            root->headCoach = temp->headCoach;
            root->tailCoach = temp->tailCoach;
            temp->headCoach = nullptr;
            temp->tailCoach = nullptr;

            bool dummy;
            root->right = removeNode(root->right, temp->trainID, dummy);
        }
    }
    if (root == nullptr) return root;

    root->height = 1 + maxValue(height(root->left), height(root->right));
    int balance = getBalance(root);

    if (balance > 1 && getBalance(root->left) >= 0)
        return rightRotate(root);
    if (balance > 1 && getBalance(root->left) < 0) {
        root->left = leftRotate(root->left);
        return rightRotate(root);
    }
    if (balance < -1 && getBalance(root->right) <= 0)
        return leftRotate(root);
    if (balance < -1 && getBalance(root->right) > 0) {
        root->right = rightRotate(root->right);
        return leftRotate(root);
    }
    return root;
}

TrainNode* TrainRegistry::searchNode(TrainNode* root, string id) {
    if (root == nullptr) return nullptr;
    if (id == root->trainID) return root;
    if (id < root->trainID) return searchNode(root->left, id);
    return searchNode(root->right, id);
}

// ============================================
// TREE TRAVERSAL METHODS
// ============================================
void TrainRegistry::inOrder(TrainNode* root) {
    if (root != nullptr) {
        inOrder(root->left);
        cout << "  [" << root->trainID << "] " << root->trainName
             << " (Height: " << root->height << ", Coaches: " << getCoachCount(root->trainID) << ")\n";
        inOrder(root->right);
    }
}


// ============================================
// MEMORY MANAGEMENT
// ============================================
void TrainRegistry::freeMemory(TrainNode* root) {
    if (root != nullptr) {
        freeMemory(root->left);
        freeMemory(root->right);
        freeCoaches(root->headCoach);
        delete root;
    }
}

void TrainRegistry::freeCoaches(CoachNode* head) {
    while (head != nullptr) {
        CoachNode* temp = head->next;
        delete head;
        head = temp;
    }
}

int TrainRegistry::countCoaches(CoachNode* head) {
    int count = 0;
    while (head != nullptr) {
        count++;
        head = head->next;
    }
    return count;
}

// ============================================
// MODULE 1: TRAIN REGISTRY - PUBLIC METHODS
// ============================================
void TrainRegistry::registerTrain(string id, string name) {
    bool success = false;
    root = insertNode(root, id, name, success);
    if (success) {
        cout << GREEN << "   [+] Train " << id << " (" << name << ") registered successfully.\n" << RESET;
        pushLog(LogOp::TRAIN_REGISTERED, id, "", -1, true, "name=" + name);
    } else {
        cout << RED << "   [x] Failed: Train " << id << " already exists!\n" << RESET;
        pushLog(LogOp::TRAIN_REGISTER_FAILED, id, "", -1, false, "duplicate_id");
    }
}

void TrainRegistry::decommissionTrain(string id) {
    TrainNode* beforeDelete = findTrain(id);
    int removedCoachCount = beforeDelete ? countCoaches(beforeDelete->headCoach) : 0;
    bool success = false;
    root = removeNode(root, id, success);
    if (success) {
        bool stillExists = (findTrain(id) != nullptr);
        if (stillExists) {
            cout << RED << "   [x] Decommission attempted but train still exists: " << id << ".\n" << RESET;
            pushLog(LogOp::TRAIN_DECOMMISSIONED, id, "", -1, false, "post_delete_verification_failed");
        } else {
            cout << YELLOW << "   [−] Train " << id << " decommissioned successfully.\n" << RESET;
            pushLog(LogOp::TRAIN_DECOMMISSIONED, id, "", -1, true, "deleted_coaches=" + to_string(removedCoachCount));
        }
    } else {
        cout << RED << "   [x] Failed: Train " << id << " not found!\n" << RESET;
        pushLog(LogOp::TRAIN_DECOMMISSION_FAILED, id, "", -1, false, "train_not_found");
    }
}

TrainNode* TrainRegistry::findTrain(string id) {
    return searchNode(root, id);
}

void TrainRegistry::displayRegistry() {
    cout << "\n" << CYAN << "======================================\n";
    cout << "     ACTIVE TRAIN FLEET (Brief)\n";
    cout << "======================================\n" << RESET;
    if (root == nullptr) {
        cout << YELLOW << "   (Registry is currently empty)\n" << RESET;
    } else {
        inOrder(root);
    }
    cout << CYAN << "======================================\n\n" << RESET;
}

// ============================================
// MODULE 2: COACH MANAGEMENT - PUBLIC METHODS
// ============================================
void TrainRegistry::addCoachAtFront(string tID, string cID, string cClass) {
    TrainNode* train = findTrain(tID);
    if (!train) {
        cout << RED << "   [x] Train " << tID << " not found!\n" << RESET;
        pushLog(LogOp::COACH_ADD_FAILED, tID, cID, -1, false, "train_not_found");
        return;
    }

    CoachNode* current = train->headCoach;
    while (current != nullptr) {
        if (current->coachID == cID) {
            cout << RED << "   [x] Coach " << cID << " already exists on Train " << tID << "!\n" << RESET;
            pushLog(LogOp::COACH_ADD_FAILED, tID, cID, -1, false, "duplicate_coach_id");
            return;
        }
        current = current->next;
    }

    CoachNode* newCoach = new CoachNode(cID, cClass);
    if (train->headCoach == nullptr) {
        train->headCoach = newCoach;
        train->tailCoach = newCoach;
    } else {
        newCoach->next = train->headCoach;
        train->headCoach->prev = newCoach;
        train->headCoach = newCoach;
    }
    cout << GREEN << "   [+] Coach " << cID << " (" << cClass << ") added to FRONT of Train " << tID << ".\n" << RESET;
    pushLog(LogOp::COACH_ADDED_FRONT, tID, cID, -1, true);
}

void TrainRegistry::addCoachAtEnd(string tID, string cID, string cClass) {
    TrainNode* train = findTrain(tID);
    if (!train) {
        cout << RED << "   [x] Train " << tID << " not found!\n" << RESET;
        pushLog(LogOp::COACH_ADD_FAILED, tID, cID, -1, false, "train_not_found");
        return;
    }

    CoachNode* current = train->headCoach;
    while (current != nullptr) {
        if (current->coachID == cID) {
            cout << RED << "   [x] Coach " << cID << " already exists on Train " << tID << "!\n" << RESET;
            pushLog(LogOp::COACH_ADD_FAILED, tID, cID, -1, false, "duplicate_coach_id");
            return;
        }
        current = current->next;
    }

    CoachNode* newCoach = new CoachNode(cID, cClass);
    if (train->tailCoach == nullptr) {
        train->headCoach = newCoach;
        train->tailCoach = newCoach;
    } else {
        train->tailCoach->next = newCoach;
        newCoach->prev = train->tailCoach;
        train->tailCoach = newCoach;
    }
    cout << GREEN << "   [+] Coach " << cID << " (" << cClass << ") added to END of Train " << tID << ".\n" << RESET;
    pushLog(LogOp::COACH_ADDED_END, tID, cID, -1, true);
}

void TrainRegistry::addCoachAtPosition(string tID, int position, string cID, string cClass) {
    TrainNode* train = findTrain(tID);
    if (!train) {
        cout << RED << "   [x] Train " << tID << " not found!\n" << RESET;
        pushLog(LogOp::COACH_ADD_FAILED, tID, cID, position, false, "train_not_found");
        return;
    }

    int count = countCoaches(train->headCoach);
    if (count == 0) {
        if (position != 1) {
            cout << RED << "   [x] Empty train: position must be 1 (got " << position << ").\n" << RESET;
            pushLog(LogOp::COACH_ADD_FAILED, tID, cID, position, false, "invalid_position_empty_train");
            return;
        }
    } else if (position < 1 || position > count + 1) {
        cout << RED << "   [x] Position out of range (valid 1.." << (count + 1) << ", got " << position << ").\n" << RESET;
        pushLog(LogOp::COACH_ADD_FAILED, tID, cID, position, false, "invalid_position");
        return;
    }

    CoachNode* scan = train->headCoach;
    while (scan != nullptr) {
        if (scan->coachID == cID) {
            cout << RED << "   [x] Coach " << cID << " already exists on Train " << tID << "!\n" << RESET;
            pushLog(LogOp::COACH_ADD_FAILED, tID, cID, position, false, "duplicate_coach_id");
            return;
        }
        scan = scan->next;
    }

    CoachNode* newCoach = new CoachNode(cID, cClass);

    if (position == 1) {
        if (train->headCoach == nullptr) {
            train->headCoach = newCoach;
            train->tailCoach = newCoach;
        } else {
            newCoach->next = train->headCoach;
            train->headCoach->prev = newCoach;
            train->headCoach = newCoach;
        }
    } else if (position == count + 1) {
        if (train->tailCoach == nullptr) {
            train->headCoach = newCoach;
            train->tailCoach = newCoach;
        } else {
            train->tailCoach->next = newCoach;
            newCoach->prev = train->tailCoach;
            train->tailCoach = newCoach;
        }
    } else {
        CoachNode* prevNode = train->headCoach;
        for (int i = 2; i < position; i++) {
            prevNode = prevNode->next;
        }
        newCoach->next = prevNode->next;
        newCoach->prev = prevNode;
        if (prevNode->next != nullptr) {
            prevNode->next->prev = newCoach;
        }
        prevNode->next = newCoach;
    }

    cout << GREEN << "   [+] Coach " << cID << " (" << cClass << ") inserted at position " << position
         << " on Train " << tID << ".\n" << RESET;
    pushLog(LogOp::COACH_ADDED_POS, tID, cID, position, true, "1-based_from_engine");
}

void TrainRegistry::removeCoach(string tID, string cID) {
    TrainNode* train = findTrain(tID);
    if (!train) {
        cout << RED << "   [x] Train " << tID << " not found!\n" << RESET;
        pushLog(LogOp::COACH_REMOVE_FAILED, tID, cID, -1, false, "train_not_found");
        return;
    }

    CoachNode* current = train->headCoach;
    while (current != nullptr) {
        if (current->coachID == cID) {
            if (current->prev != nullptr) {
                current->prev->next = current->next;
            } else {
                train->headCoach = current->next;
            }
            if (current->next != nullptr) {
                current->next->prev = current->prev;
            } else {
                train->tailCoach = current->prev;
            }
            delete current;
            cout << YELLOW << "   [−] Coach " << cID << " removed from Train " << tID << ".\n" << RESET;
            pushLog(LogOp::COACH_REMOVED, tID, cID, -1, true);
            return;
        }
        current = current->next;
    }
    cout << RED << "   [x] Coach " << cID << " does not exist on Train " << tID << "!\n" << RESET;
    pushLog(LogOp::COACH_REMOVE_FAILED, tID, cID, -1, false, "coach_not_found");
}

void TrainRegistry::reverseTrain(string tID) {
    TrainNode* train = findTrain(tID);
    if (!train) {
        cout << RED << "   [x] Train " << tID << " not found!\n" << RESET;
        pushLog(LogOp::TRAIN_REVERSED, tID, "", -1, false, "train_not_found");
        return;
    }

    CoachNode* current = train->headCoach;
    CoachNode* temp = nullptr;

    while (current != nullptr) {
        temp = current->prev;
        current->prev = current->next;
        current->next = temp;
        current = current->prev;
    }

    if (train->headCoach != nullptr) {
        temp = train->headCoach;
        train->headCoach = train->tailCoach;
        train->tailCoach = temp;
    }
    cout << CYAN << "   [~] Train " << tID << " orientation reversed!\n" << RESET;
    pushLog(LogOp::TRAIN_REVERSED, tID, "", -1, true);
}

void TrainRegistry::displayTrainCoaches(string tID, bool forward) {
    TrainNode* train = findTrain(tID);
    if (!train) {
        cout << RED << "   [x] Train " << tID << " not found!\n" << RESET;
        return;
    }

    cout << "\n   " << string(45, '=') << "\n";
    cout << "   | Train: [" << tID << "] - ";
    if (forward) cout << "FORWARD PATROL";
    else cout << "REVERSE PATROL";
    cout << "   |\n";
    cout << "   " << string(45, '=') << "\n";

    if (train->headCoach == nullptr) {
        cout << "   (Empty Train - No coaches)\n\n";
        return;
    }

    cout << "   ";
    CoachNode* current = forward ? train->headCoach : train->tailCoach;

    cout << "-> (ENGINE) ";

    bool first = true;
    while (current != nullptr) {
        if (!first) {
            cout << " -> ";
        }
        cout << "[" << current->coachID << "|" << current->coachClass << "]";
        current = forward ? current->next : current->prev;
        first = false;
    }

    cout << "->  (CABOOSE)\n\n";
}

int TrainRegistry::getCoachCount(string tID) {
    TrainNode* train = findTrain(tID);
    if (!train) return 0;
    return countCoaches(train->headCoach);
}

// ============================================
// MODULE 3: RAILWAY NETWORK IMPLEMENTATION
// ============================================
void TrainRegistry::addStation(string stationID, string stationName) {
    if (stationCount >= 15) {
        cout << RED << "   [!] Maximum 15 stations allowed!\n" << RESET;
        pushLog(LogOp::STATION_ADD_FAILED, stationID, stationName, -1, false, "max_stations");
        return;
    }

    if (!stations) {
        stations = new Station[15];
    }

    for (int i = 0; i < stationCount; i++) {
        if (stations[i].stationID == stationID) {
            cout << RED << "   [!] Station " << stationID << " already exists!\n" << RESET;
            pushLog(LogOp::STATION_ADD_FAILED, stationID, stationName, -1, false, "duplicate_id");
            return;
        }
    }

    stations[stationCount].stationID = stationID;
    stations[stationCount].stationName = stationName;
    stations[stationCount].routes = nullptr;
    stationCount++;

    cout << GREEN << "   [+] Station " << stationID << " (" << stationName << ") added.\n" << RESET;
    pushLog(LogOp::STATION_ADDED, stationID, stationName, -1, true);
}

void TrainRegistry::removeStation(string stationID) {
    int idx = findStationIndex(stationID);
    if (idx == -1) {
        cout << RED << "   [!] Station " << stationID << " not found!\n" << RESET;
        pushLog(LogOp::STATION_REMOVE_FAILED, stationID, "", -1, false);
        return;
    }

    RouteNode* route = stations[idx].routes;
    while (route) {
        RouteNode* temp = route;
        route = route->next;
        delete temp;
    }

    for (int i = 0; i < stationCount; i++) {
        if (i != idx) {
            RouteNode* curr = stations[i].routes;
            RouteNode* prev = nullptr;
            while (curr) {
                if (curr->destStationID == stationID) {
                    if (prev) {
                        prev->next = curr->next;
                    } else {
                        stations[i].routes = curr->next;
                    }
                    delete curr;
                    curr = prev ? prev->next : stations[i].routes;
                } else {
                    prev = curr;
                    curr = curr->next;
                }
            }
        }
    }

    for (int i = idx; i < stationCount - 1; i++) {
        stations[i] = stations[i + 1];
    }
    stationCount--;

    cout << YELLOW << "   [-] Station " << stationID << " removed.\n" << RESET;
    pushLog(LogOp::STATION_REMOVED, stationID, "", -1, true);
}

void TrainRegistry::addRoute(string fromStation, string toStation, int distance) {
    addRoute(fromStation, toStation, distance, distance);
}

void TrainRegistry::addRoute(string fromStation, string toStation, int distance, int travelTime) {
    int fromIdx = findStationIndex(fromStation);
    int toIdx = findStationIndex(toStation);

    if (fromIdx == -1 || toIdx == -1) {
        cout << RED << "   [!] One or both stations not found!\n" << RESET;
        pushLog(LogOp::ROUTE_ADD_FAILED, fromStation, toStation, -1, false, "station_not_found");
        return;
    }

    RouteNode* curr = stations[fromIdx].routes;
    while (curr) {
        if (curr->destStationID == toStation) {
            cout << RED << "   [!] Route already exists!\n" << RESET;
            pushLog(LogOp::ROUTE_ADD_FAILED, fromStation, toStation, -1, false, "duplicate_route");
            return;
        }
        curr = curr->next;
    }

    RouteNode* newRoute = new RouteNode(toStation, distance, travelTime);
    newRoute->next = stations[fromIdx].routes;
    stations[fromIdx].routes = newRoute;

    cout << GREEN << "   [+] Route " << fromStation << "->" << toStation << " (dist " << distance
         << " | time " << travelTime << ")\n" << RESET;
    pushLog(LogOp::ROUTE_ADDED, fromStation, toStation, distance, true, "travelTime=" + to_string(travelTime));
}

void TrainRegistry::removeRoute(string fromStation, string toStation) {
    int fromIdx = findStationIndex(fromStation);
    if (fromIdx == -1) {
        cout << RED << "   [!] Station not found!\n" << RESET;
        pushLog(LogOp::ROUTE_REMOVE_FAILED, fromStation, toStation, -1, false, "from_not_found");
        return;
    }

    RouteNode* curr = stations[fromIdx].routes;
    RouteNode* prev = nullptr;

    while (curr) {
        if (curr->destStationID == toStation) {
            if (prev) {
                prev->next = curr->next;
            } else {
                stations[fromIdx].routes = curr->next;
            }
            delete curr;
            cout << YELLOW << "   [-] Route " << fromStation << "->" << toStation << " removed.\n" << RESET;
            pushLog(LogOp::ROUTE_REMOVED, fromStation, toStation, -1, true);
            return;
        }
        prev = curr;
        curr = curr->next;
    }

    cout << RED << "   [!] Route not found!\n" << RESET;
    pushLog(LogOp::ROUTE_REMOVE_FAILED, fromStation, toStation, -1, false, "route_not_found");
}

int TrainRegistry::findStationIndex(string stationID) {
    for (int i = 0; i < stationCount; i++) {
        if (stations[i].stationID == stationID) return i;
    }
    return -1;
}

int TrainRegistry::getEdgeWeight(int fromIdx, const string& toStationID, bool byDistance) {
    if (fromIdx < 0 || fromIdx >= stationCount) return -1;
    RouteNode* e = stations[fromIdx].routes;
    while (e) {
        if (e->destStationID == toStationID) {
            return byDistance ? e->distance : e->travelTime;
        }
        e = e->next;
    }
    return -1;
}

void TrainRegistry::findShortestPath(string fromStation, string toStation, bool byDistance) {
    int fromIdx = findStationIndex(fromStation);
    int toIdx = findStationIndex(toStation);

    if (fromIdx == -1 || toIdx == -1) {
        cout << RED << "   [!] Station not found!\n" << RESET;
        return;
    }

    int* distances = new int[stationCount];
    string* prev = new string[stationCount];
    bool* visited = new bool[stationCount];

    for (int i = 0; i < stationCount; i++) {
        distances[i] = GRAPH_INF;
        visited[i] = false;
        prev[i] = "";
    }

    distances[fromIdx] = 0;

    for (int count = 0; count < stationCount - 1; count++) {
        int u = -1;
        int minD = GRAPH_INF;

        for (int v = 0; v < stationCount; v++) {
            if (!visited[v] && distances[v] < GRAPH_INF && distances[v] < minD) {
                minD = distances[v];
                u = v;
            }
        }

        if (u == -1 || distances[u] >= GRAPH_INF) break;
        visited[u] = true;

        RouteNode* edge = stations[u].routes;
        while (edge) {
            int v = findStationIndex(edge->destStationID);
            int w = byDistance ? edge->distance : edge->travelTime;
            if (v != -1 && !visited[v] && distances[u] < GRAPH_INF &&
                distances[u] + w < distances[v]) {
                distances[v] = distances[u] + w;
                prev[v] = stations[u].stationID;
            }
            edge = edge->next;
        }
    }

    cout << GREEN << "   Shortest path from " << fromStation << " to " << toStation;
    if (byDistance) {
        cout << " (by distance)";
    } else {
        cout << " (by travel time)";
    }
    cout << ":\n";

    if (distances[toIdx] >= GRAPH_INF) {
        cout << "   No path exists between these stations.\n" << RESET;
    } else {
        string metricLabel = byDistance ? "Total distance" : "Total time";
        string metricUnit = byDistance ? "mi" : "min";
        cout << "   " << metricLabel << ": " << distances[toIdx] << " " << metricUnit << "\n";

        int segIdx[20];
        int nSeg = 0;
        int cidx = toIdx;
        while (cidx != fromIdx) {
            if (nSeg >= 20) break;
            segIdx[nSeg++] = cidx;
            string p = prev[cidx];
            if (p == "") break;
            cidx = findStationIndex(p);
            if (cidx == -1) break;
        }

        string pathAccum = stations[fromIdx].stationID;
        for (int i = nSeg - 1; i >= 0; i--) {
            pathAccum = pathAccum + " >> " + stations[segIdx[i]].stationID;
        }
        cout << "   Path: " << pathAccum << "\n";

        cout << CYAN << "   --- Hop-by-hop (cumulative " << (byDistance ? "distance" : "time") << ") ---\n" << RESET;
        cout << "   Step | Station | Cumulative(" << metricUnit << ")\n";
        cout << "   " << string(36, '-') << "\n";
        int u = fromIdx;
        int cum = 0;
        cout << "      0 | " << stations[u].stationID << " | 0\n";
        int step = 1;
        for (int i = nSeg - 1; i >= 0; i--) {
            int v = segIdx[i];
            int w = getEdgeWeight(u, stations[v].stationID, byDistance);
            if (w < 0) w = 0;
            cum += w;
            cout << "   " << step << " | " << stations[v].stationID << " | " << cum << "\n";
            u = v;
            step++;
        }
        cout << RESET;
    }

    delete[] distances;
    delete[] prev;
    delete[] visited;
}

void TrainRegistry::displayNetwork() {
    cout << "\n" << CYAN << "====== RAILWAY NETWORK ======\n" << RESET;
    cout << "Total Stations: " << stationCount << "/15\n";
    for (int i = 0; i < stationCount; i++) {
        cout << "\n[" << stations[i].stationID << "] " << stations[i].stationName << "\n";
        cout << "   Routes: ";
        if (stations[i].routes == nullptr) {
            cout << "(None)";
        } else {
            RouteNode* route = stations[i].routes;
            while (route) {
                cout << route->destStationID << "(d" << route->distance << "/t" << route->travelTime << ") ";
                route = route->next;
            }
        }
        cout << "\n";
    }
    cout << CYAN << "=============================\n\n" << RESET;
}

// ============================================
// MODULE 4: SEATING CHART IMPLEMENTATION
// ============================================
int TrainRegistry::hashFunction(int seatNumber) {
    return seatNumber % HASH_TABLE_SIZE;
}

void TrainRegistry::clearSeatStorage() {
    freeSeatBST(seatBST);
    seatBST = nullptr;
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        while (seatHashTable[i]) {
            SeatHashNode* t = seatHashTable[i];
            seatHashTable[i] = seatHashTable[i]->next;
            delete t;
        }
    }
    totalSeatCount = 0;
}

void TrainRegistry::initializeSeats(int totalSeats) {
    if (totalSeats <= 0 || totalSeats > MAX_TOTAL_SEATS) {
        cout << RED << "   [!] Invalid seat count (must be 1.." << MAX_TOTAL_SEATS << ").\n" << RESET;
        pushLog(LogOp::SEATS_INIT_FAILED, "", "", totalSeats, false, "invalid_count");
        return;
    }

    clearSeatStorage();

    for (int s = 1; s <= totalSeats; s++) {
        int h = hashFunction(s);
        SeatHashNode* node = new SeatHashNode(s, false);
        node->next = seatHashTable[h];
        seatHashTable[h] = node;
        seatBST = insertSeatBST(seatBST, s, false);
    }
    totalSeatCount = totalSeats;

    cout << GREEN << "   [+] Initialized " << totalSeats << " seats (hash table + BST).\n" << RESET;
    pushLog(LogOp::SEATS_INITIALIZED, "", "", totalSeats, true, "range_1_to_N");
}

void TrainRegistry::bookSeat(int seatNumber) {
    if (totalSeatCount > 0 && (seatNumber < 1 || seatNumber > totalSeatCount)) {
        cout << RED << "   [!] Seat " << seatNumber << " is out of chart range (1.." << totalSeatCount << ").\n" << RESET;
        pushLog(LogOp::SEAT_BOOKED, "", "", seatNumber, false, "out_of_range");
        return;
    }

    int hash = hashFunction(seatNumber);
    SeatHashNode* curr = seatHashTable[hash];

    while (curr) {
        if (curr->seatNumber == seatNumber) {
            if (curr->isBooked) {
                cout << RED << "   [!] Seat " << seatNumber << " already booked!\n" << RESET;
                pushLog(LogOp::SEAT_BOOKED, "", "", seatNumber, false, "already_booked");
            } else {
                curr->isBooked = true;
                updateSeatBSTStatus(seatNumber, true);
                cout << GREEN << "   [+] Seat " << seatNumber << " booked.\n" << RESET;
                pushLog(LogOp::SEAT_BOOKED, "", "", seatNumber, true);
            }
            return;
        }
        curr = curr->next;
    }

    SeatHashNode* newSeat = new SeatHashNode(seatNumber, true);
    newSeat->next = seatHashTable[hash];
    seatHashTable[hash] = newSeat;

    seatBST = insertSeatBST(seatBST, seatNumber, true);

    cout << GREEN << "   [+] Seat " << seatNumber << " booked.\n" << RESET;
    pushLog(LogOp::SEAT_BOOKED, "", "", seatNumber, true, "dynamic_seat_add");
}

void TrainRegistry::cancelSeat(int seatNumber) {
    if (totalSeatCount > 0 && (seatNumber < 1 || seatNumber > totalSeatCount)) {
        cout << RED << "   [!] Seat " << seatNumber << " is out of chart range (1.." << totalSeatCount << ").\n" << RESET;
        pushLog(LogOp::SEAT_CANCELLED, "", "", seatNumber, false, "out_of_range");
        return;
    }

    int hash = hashFunction(seatNumber);
    SeatHashNode* curr = seatHashTable[hash];

    while (curr) {
        if (curr->seatNumber == seatNumber) {
            if (!curr->isBooked) {
                cout << RED << "   [!] Seat " << seatNumber << " not booked!\n" << RESET;
                pushLog(LogOp::SEAT_CANCELLED, "", "", seatNumber, false, "not_booked");
            } else {
                curr->isBooked = false;
                updateSeatBSTStatus(seatNumber, false);
                cout << YELLOW << "   [-] Seat " << seatNumber << " cancelled.\n" << RESET;
                pushLog(LogOp::SEAT_CANCELLED, "", "", seatNumber, true);
            }
            return;
        }
        curr = curr->next;
    }

    cout << RED << "   [!] Seat " << seatNumber << " not found!\n" << RESET;
    pushLog(LogOp::SEAT_CANCELLED, "", "", seatNumber, false, "not_found");
}

void TrainRegistry::removeSeat(int seatNumber) {
    if (totalSeatCount > 0 && (seatNumber < 1 || seatNumber > totalSeatCount)) {
        cout << RED << "   [!] Seat " << seatNumber << " is out of chart range (1.." << totalSeatCount << ").\n" << RESET;
        pushLog(LogOp::SEAT_REMOVED, "", "", seatNumber, false, "out_of_range");
        return;
    }

    bool wasBooked = false;
    bool hashDeleted = deleteSeatFromHash(seatNumber, wasBooked);
    if (!hashDeleted) {
        cout << RED << "   [!] Seat " << seatNumber << " not found for deletion.\n" << RESET;
        pushLog(LogOp::SEAT_REMOVED, "", "", seatNumber, false, "hash_not_found");
        return;
    }

    bool bstDeleted = false;
    seatBST = deleteSeatBST(seatBST, seatNumber, bstDeleted);
    if (!bstDeleted) {
        cout << YELLOW << "   [!] Seat " << seatNumber << " removed from hash but missing in BST.\n" << RESET;
        pushLog(LogOp::SEAT_REMOVED, "", "", seatNumber, false, "bst_not_found_after_hash_delete");
        return;
    }

    cout << YELLOW << "   [-] Seat " << seatNumber << " removed from chart.\n" << RESET;
    pushLog(LogOp::SEAT_REMOVED, "", "", seatNumber, true, wasBooked ? "was_booked" : "was_available");
}

void TrainRegistry::checkSeatStatus(int seatNumber) {
    int hash = hashFunction(seatNumber);
    SeatHashNode* curr = seatHashTable[hash];

    while (curr) {
        if (curr->seatNumber == seatNumber) {
            cout << "   Seat " << seatNumber << ": " << (curr->isBooked ? (YELLOW + string("BOOKED")) : (GREEN + string("AVAILABLE"))) << RESET << "\n";
            return;
        }
        curr = curr->next;
    }

    cout << RED << "   Seat " << seatNumber << ": NOT FOUND\n" << RESET;
}

SeatBSTNode* TrainRegistry::insertSeatBST(SeatBSTNode* node, int seatNumber, bool isBooked) {
    if (node == nullptr) {
        return new SeatBSTNode(seatNumber, isBooked);
    }

    if (seatNumber < node->seatNumber) {
        node->left = insertSeatBST(node->left, seatNumber, isBooked);
    } else if (seatNumber > node->seatNumber) {
        node->right = insertSeatBST(node->right, seatNumber, isBooked);
    } else {
        node->isBooked = isBooked;
    }

    return node;
}

SeatBSTNode* TrainRegistry::searchSeatBST(SeatBSTNode* node, int seatNumber) {
    if (node == nullptr) return nullptr;
    if (seatNumber == node->seatNumber) return node;
    if (seatNumber < node->seatNumber) return searchSeatBST(node->left, seatNumber);
    return searchSeatBST(node->right, seatNumber);
}

SeatBSTNode* TrainRegistry::minSeatNode(SeatBSTNode* node) {
    SeatBSTNode* current = node;
    while (current && current->left != nullptr) {
        current = current->left;
    }
    return current;
}

SeatBSTNode* TrainRegistry::deleteSeatBST(SeatBSTNode* node, int seatNumber, bool& deleted) {
    if (node == nullptr) return node;

    if (seatNumber < node->seatNumber) {
        node->left = deleteSeatBST(node->left, seatNumber, deleted);
    } else if (seatNumber > node->seatNumber) {
        node->right = deleteSeatBST(node->right, seatNumber, deleted);
    } else {
        deleted = true;
        if (node->left == nullptr) {
            SeatBSTNode* temp = node->right;
            delete node;
            return temp;
        } else if (node->right == nullptr) {
            SeatBSTNode* temp = node->left;
            delete node;
            return temp;
        }

        SeatBSTNode* temp = minSeatNode(node->right);
        node->seatNumber = temp->seatNumber;
        node->isBooked = temp->isBooked;
        bool dummy = false;
        node->right = deleteSeatBST(node->right, temp->seatNumber, dummy);
    }

    return node;
}

bool TrainRegistry::deleteSeatFromHash(int seatNumber, bool& wasBooked) {
    int hash = hashFunction(seatNumber);
    SeatHashNode* curr = seatHashTable[hash];
    SeatHashNode* prev = nullptr;

    while (curr) {
        if (curr->seatNumber == seatNumber) {
            wasBooked = curr->isBooked;
            if (prev != nullptr) {
                prev->next = curr->next;
            } else {
                seatHashTable[hash] = curr->next;
            }
            delete curr;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }

    return false;
}

void TrainRegistry::updateSeatBSTStatus(int seatNumber, bool isBooked) {
    SeatBSTNode* node = searchSeatBST(seatBST, seatNumber);
    if (node != nullptr) {
        node->isBooked = isBooked;
    }
}

void TrainRegistry::inOrderSeats(SeatBSTNode* node) {
    if (node != nullptr) {
        inOrderSeats(node->left);
        cout << "   Seat " << node->seatNumber << ": " << (node->isBooked ? (YELLOW + string("BOOKED")) : (GREEN + string("AVAILABLE"))) << RESET << "\n";
        inOrderSeats(node->right);
    }
}

void TrainRegistry::displayAvailableSeats() {
    cout << "\n" << CYAN << "=== AVAILABLE SEATS ===\n" << RESET;
    bool found = false;
    if (seatBST) {
        SeatBSTNode* stack[SEAT_BST_STACK_MAX];
        int top = -1;
        SeatBSTNode* current = seatBST;

        while (current || top >= 0) {
            while (current) {
                stack[++top] = current;
                current = current->left;
            }
            current = stack[top--];
            if (!current->isBooked) {
                cout << "   Seat " << current->seatNumber << "\n";
                found = true;
            }
            current = current->right;
        }
    }
    if (!found) cout << "   (No available seats)\n";
    cout << CYAN << "========================\n\n" << RESET;
}

void TrainRegistry::displayBookedSeats() {
    cout << "\n" << CYAN << "==== BOOKED SEATS ====\n" << RESET;
    bool found = false;
    if (seatBST) {
        SeatBSTNode* stack[SEAT_BST_STACK_MAX];
        int top = -1;
        SeatBSTNode* current = seatBST;

        while (current || top >= 0) {
            while (current) {
                stack[++top] = current;
                current = current->left;
            }
            current = stack[top--];
            if (current->isBooked) {
                cout << "   Seat " << current->seatNumber << "\n";
                found = true;
            }
            current = current->right;
        }
    }
    if (!found) cout << "   (No booked seats)\n";
    cout << CYAN << "======================\n\n" << RESET;
}

void TrainRegistry::displayAllSeats() {
    cout << "\n" << CYAN << "=== ALL SEATS (SORTED) ===\n" << RESET;
    if (seatBST == nullptr) {
        cout << "   (No seats)\n";
    } else {
        inOrderSeats(seatBST);
    }
    cout << CYAN << "==========================\n\n" << RESET;
}

void TrainRegistry::freeSeatBST(SeatBSTNode* node) {
    if (node != nullptr) {
        freeSeatBST(node->left);
        freeSeatBST(node->right);
        delete node;
    }
}

void TrainRegistry::clearStationStorage() {
    if (!stations) {
        stationCount = 0;
        return;
    }
    for (int i = 0; i < stationCount; i++) {
        RouteNode* r = stations[i].routes;
        while (r) {
            RouteNode* t = r;
            r = r->next;
            delete t;
        }
        stations[i].routes = nullptr;
    }
    delete[] stations;
    stations = nullptr;
    stationCount = 0;
}

void TrainRegistry::countTrainNodes(TrainNode* node, int& count) {
    if (!node) return;
    count++;
    countTrainNodes(node->left, count);
    countTrainNodes(node->right, count);
}

void TrainRegistry::saveTrainNodes(ofstream& outFile, TrainNode* node) {
    if (!node) return;
    int coachCount = countCoaches(node->headCoach);
    outFile << quoted(node->trainID) << " " << quoted(node->trainName) << " " << coachCount << "\n";
    CoachNode* c = node->headCoach;
    while (c) {
        outFile << quoted(c->coachID) << " " << quoted(c->coachClass) << "\n";
        c = c->next;
    }
    saveTrainNodes(outFile, node->left);
    saveTrainNodes(outFile, node->right);
}

void TrainRegistry::saveTrainTreeShape(ofstream& outFile, TrainNode* node) {
    if (!node) {
        outFile << "NULL\n";
        return;
    }
    outFile << "NODE " << quoted(node->trainID) << " " << quoted(node->trainName) << "\n";
    saveTrainTreeShape(outFile, node->left);
    saveTrainTreeShape(outFile, node->right);
}

void TrainRegistry::saveSeatTreeShape(ofstream& outFile, SeatBSTNode* node) {
    if (!node) {
        outFile << "NULL\n";
        return;
    }
    outFile << "NODE " << node->seatNumber << " " << (node->isBooked ? 1 : 0) << "\n";
    saveSeatTreeShape(outFile, node->left);
    saveSeatTreeShape(outFile, node->right);
}

// ============================================
// MODULE 5: OPERATION LOGGING IMPLEMENTATION
// ============================================
void TrainRegistry::pushLog(string operation, string trainID, string coachID, int seatNumber, bool status, string detail) {
    if (suppressLogging) return;
    LogEntry* newLog = new LogEntry(operation, trainID, coachID, seatNumber, status, detail);
    newLog->next = logStack;
    logStack = newLog;
}

void TrainRegistry::displayOperationLog() {
    cout << "\n" << CYAN << "===== OPERATION LOG (Latest First) =====\n" << RESET;
    if (logStack == nullptr) {
        cout << "   (No operations logged)\n";
    } else {
        LogEntry* curr = logStack;
        int count = 1;
        while (curr && count <= 50) {
            cout << "   [" << count << "] " << curr->operation;
            if (curr->trainID != "") cout << " (Train: " << curr->trainID << ")";
            if (curr->coachID != "") cout << " (Coach: " << curr->coachID << ")";
            if (curr->seatNumber != -1) cout << " (Seat: " << curr->seatNumber << ")";
            if (curr->detail != "") cout << " [" << curr->detail << "]";
            cout << " - " << (curr->status ? (GREEN + string("OK")) : (RED + string("FAILED"))) << RESET << "\n";
            curr = curr->next;
            count++;
        }
    }
    cout << CYAN << "========================================\n\n" << RESET;
}

void TrainRegistry::validateLogConsistency() {
    cout << "\n" << CYAN << "Validating log consistency...\n" << RESET;

    LogEntry* curr = logStack;
    int issues = 0;
    auto hasSuccessfulDecommission = [&](const string& trainID) -> bool {
        LogEntry* probe = logStack;
        while (probe) {
            if (probe->status &&
                probe->operation == LogOp::TRAIN_DECOMMISSIONED &&
                probe->trainID == trainID) {
                return true;
            }
            probe = probe->next;
        }
        return false;
    };

    while (curr) {
        if (!curr->status) {
            curr = curr->next;
            continue;
        }

        const string& op = curr->operation;

        if (op == LogOp::TRAIN_REGISTERED) {
            if (curr->trainID != "" && !findTrain(curr->trainID) && !hasSuccessfulDecommission(curr->trainID)) {
                cout << YELLOW << "   [!] OK log but train not in registry: " << curr->trainID << "\n" << RESET;
                issues++;
            }
        } else if (op == LogOp::COACH_ADDED_FRONT || op == LogOp::COACH_ADDED_END || op == LogOp::COACH_ADDED_POS) {
            if (curr->trainID != "" && !findTrain(curr->trainID) && !hasSuccessfulDecommission(curr->trainID)) {
                cout << YELLOW << "   [!] Coach op references missing train: " << curr->trainID << "\n" << RESET;
                issues++;
            }
        } else if (op == LogOp::COACH_REMOVED || op == LogOp::TRAIN_REVERSED) {
            if (curr->trainID != "" && !findTrain(curr->trainID) && !hasSuccessfulDecommission(curr->trainID)) {
                cout << YELLOW << "   [!] Op references missing train: " << curr->trainID << "\n" << RESET;
                issues++;
            }
        } else if (op == LogOp::TRAIN_DECOMMISSIONED) {
            if (curr->trainID != "" && findTrain(curr->trainID) != nullptr) {
                cout << YELLOW << "   [!] Decommission marked OK but train still exists: " << curr->trainID << "\n" << RESET;
                issues++;
            }
        } else if (op == LogOp::STATION_ADDED) {
            if (curr->trainID != "" && findStationIndex(curr->trainID) == -1) {
                cout << YELLOW << "   [!] Station added OK but station missing: " << curr->trainID << "\n" << RESET;
                issues++;
            }
        } else if (op == LogOp::ROUTE_ADDED) {
            int a = findStationIndex(curr->trainID);
            int b = findStationIndex(curr->coachID);
            if (a != -1 && b != -1) {
                RouteNode* r = stations[a].routes;
                bool foundEdge = false;
                while (r) {
                    if (r->destStationID == curr->coachID) {
                        foundEdge = true;
                        break;
                    }
                    r = r->next;
                }
                if (!foundEdge) {
                    cout << YELLOW << "   [!] ROUTE_ADDED OK but edge not in graph: " << curr->trainID << " -> "
                         << curr->coachID << "\n" << RESET;
                    issues++;
                }
            }
        }

        curr = curr->next;
    }

    if (issues == 0) {
        cout << GREEN << "   [+] Log consistency validated. No issues found.\n" << RESET;
    } else {
        cout << YELLOW << "   [!] Found " << issues << " potential consistency issues.\n" << RESET;
    }
    cout << CYAN << "\n" << RESET;
}

void TrainRegistry::clearLog() {
    while (logStack) {
        LogEntry* temp = logStack;
        logStack = logStack->next;
        delete temp;
    }
}

void TrainRegistry::saveLogToFile(string filename) {
    ofstream outFile(filename);
    if (!outFile) {
        cout << RED << "   [!] Error opening file!\n" << RESET;
        return;
    }

    outFile << "==========================================\n";
    outFile << "  OPERATION LOG - LATEST FIRST\n";
    outFile << "==========================================\n\n";

    LogEntry* curr = logStack;
    int count = 1;

    while (curr) {
        outFile << count << ". " << curr->operation;
        if (curr->trainID != "") outFile << " | Train: " << curr->trainID;
        if (curr->coachID != "") outFile << " | Coach: " << curr->coachID;
        if (curr->seatNumber != -1) outFile << " | Seat: " << curr->seatNumber;
        if (curr->detail != "") outFile << " | Detail: " << curr->detail;
        outFile << " | Status: " << (curr->status ? "OK" : "FAILED") << "\n";
        curr = curr->next;
        count++;
    }

    outFile.close();
    cout << GREEN << "   [+] Log saved to " << filename << "\n" << RESET;
}

void TrainRegistry::saveSystemState(string filename) {
    ofstream outFile(filename);
    if (!outFile) {
        cout << RED << "   [!] Error opening file!\n" << RESET;
        return;
    }
    outFile << "IRON_NEXUS_STATE_V1\n";
    outFile << "SEATS " << totalSeatCount << "\n";
    for (int s = 1; s <= totalSeatCount; s++) {
        int hash = hashFunction(s);
        SeatHashNode* curr = seatHashTable[hash];
        bool found = false;
        bool booked = false;
        while (curr) {
            if (curr->seatNumber == s) {
                booked = curr->isBooked;
                found = true;
                break;
            }
            curr = curr->next;
        }
        if (found) {
            outFile << s << " " << (booked ? 1 : 0) << "\n";
        } else {
            outFile << s << " 0\n";
        }
    }

    outFile << "STATIONS " << stationCount << "\n";
    for (int i = 0; i < stationCount; i++) {
        outFile << quoted(stations[i].stationID) << " " << quoted(stations[i].stationName) << "\n";
    }

    int routeCount = 0;
    for (int i = 0; i < stationCount; i++) {
        RouteNode* r = stations[i].routes;
        while (r) {
            routeCount++;
            r = r->next;
        }
    }
    outFile << "ROUTES " << routeCount << "\n";
    for (int i = 0; i < stationCount; i++) {
        RouteNode* r = stations[i].routes;
        while (r) {
            outFile << quoted(stations[i].stationID) << " " << quoted(r->destStationID) << " "
                    << r->distance << " " << r->travelTime << "\n";
            r = r->next;
        }
    }

    int trainCount = 0;
    countTrainNodes(root, trainCount);
    outFile << "TRAINS " << trainCount << "\n";
    saveTrainNodes(outFile, root);

    int logCount = 0;
    LogEntry* currLog = logStack;
    while (currLog) {
        logCount++;
        currLog = currLog->next;
    }
    outFile << "LOGS " << logCount << "\n";
    currLog = logStack;
    while (currLog) {
        outFile << quoted(currLog->operation) << " " << quoted(currLog->trainID) << " " << quoted(currLog->coachID)
                << " " << currLog->seatNumber << " " << (currLog->status ? 1 : 0) << " " << quoted(currLog->detail) << "\n";
        currLog = currLog->next;
    }

    outFile.close();
    cout << GREEN << "   [+] System state saved to " << filename << "\n" << RESET;
}

bool TrainRegistry::loadSystemState(string filename) {
    ifstream inFile(filename);
    if (!inFile) {
        cout << RED << "   [!] Error opening file!\n" << RESET;
        return false;
    }

    string header;
    inFile >> header;
    if (header != "IRON_NEXUS_STATE_V1") {
        cout << RED << "   [!] Unsupported state file format.\n" << RESET;
        return false;
    }

    suppressLogging = true;
    freeMemory(root);
    root = nullptr;
    clearStationStorage();
    clearSeatStorage();
    clearLog();

    string section;
    int count = 0;

    inFile >> section >> count;
    if (section != "SEATS") {
        suppressLogging = false;
        return false;
    }
    if (count > 0) {
        initializeSeats(count);
        for (int i = 0; i < count; i++) {
            int seatNum = 0;
            int booked = 0;
            inFile >> seatNum >> booked;
            if (booked == 1) {
                bookSeat(seatNum);
            }
        }
    } else {
        totalSeatCount = 0;
        for (int i = 0; i < count; i++) {
            int seatNum = 0;
            int booked = 0;
            inFile >> seatNum >> booked;
        }
    }

    inFile >> section >> count;
    if (section != "STATIONS") {
        suppressLogging = false;
        return false;
    }
    for (int i = 0; i < count; i++) {
        string id, name;
        inFile >> quoted(id) >> quoted(name);
        addStation(id, name);
    }

    inFile >> section >> count;
    if (section != "ROUTES") {
        suppressLogging = false;
        return false;
    }
    for (int i = 0; i < count; i++) {
        string from, to;
        int dist = 0, time = 0;
        inFile >> quoted(from) >> quoted(to) >> dist >> time;
        addRoute(from, to, dist, time);
    }

    inFile >> section >> count;
    if (section != "TRAINS") {
        suppressLogging = false;
        return false;
    }
    for (int i = 0; i < count; i++) {
        string trainID, trainName;
        int coachCount = 0;
        inFile >> quoted(trainID) >> quoted(trainName) >> coachCount;
        registerTrain(trainID, trainName);
        for (int c = 0; c < coachCount; c++) {
            string coachID, coachClass;
            inFile >> quoted(coachID) >> quoted(coachClass);
            addCoachAtEnd(trainID, coachID, coachClass);
        }
    }

    inFile >> section >> count;
    if (section != "LOGS") {
        suppressLogging = false;
        return false;
    }
    clearLog();
    string* opArr = new string[count];
    string* trainArr = new string[count];
    string* coachArr = new string[count];
    int* seatArr = new int[count];
    bool* statusArr = new bool[count];
    string* detailArr = new string[count];

    for (int i = 0; i < count; i++) {
        int statusInt = 0;
        inFile >> quoted(opArr[i]) >> quoted(trainArr[i]) >> quoted(coachArr[i]) >> seatArr[i] >> statusInt >> quoted(detailArr[i]);
        statusArr[i] = (statusInt == 1);
    }

    suppressLogging = false;
    for (int i = count - 1; i >= 0; i--) {
        pushLog(opArr[i], trainArr[i], coachArr[i], seatArr[i], statusArr[i], detailArr[i]);
    }

    delete[] opArr;
    delete[] trainArr;
    delete[] coachArr;
    delete[] seatArr;
    delete[] statusArr;
    delete[] detailArr;

    cout << GREEN << "   [+] System state loaded from " << filename << "\n" << RESET;
    return true;
}

void TrainRegistry::saveTrainTreeToFile(string filename) {
    ofstream outFile(filename);
    if (!outFile) {
        cout << RED << "   [!] Error opening file!\n" << RESET;
        return;
    }
    outFile << "TRAIN_AVL_PREORDER\n";
    saveTrainTreeShape(outFile, root);
    outFile.close();
    cout << GREEN << "   [+] Train AVL tree saved to " << filename << "\n" << RESET;
}

void TrainRegistry::saveSeatTreeToFile(string filename) {
    ofstream outFile(filename);
    if (!outFile) {
        cout << RED << "   [!] Error opening file!\n" << RESET;
        return;
    }
    outFile << "SEAT_BST_PREORDER\n";
    saveSeatTreeShape(outFile, seatBST);
    outFile.close();
    cout << GREEN << "   [+] Seat BST tree saved to " << filename << "\n" << RESET;
}
