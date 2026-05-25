#include "TrainRegistry.h"
#include <iostream>

using namespace std;

namespace {
void consumeRestOfLine() {
    int ch;
    while ((ch = cin.get()) != '\n' && ch != EOF) {
    }
}

int readInt(const string& prompt) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value) {
            consumeRestOfLine();
            return value;
        }
        cin.clear();
        consumeRestOfLine();
        cout << RED << "   [!] Invalid number. Try again.\n" << RESET;
    }
}

string readLine(const string& prompt) {
    string value;
    cout << prompt;
    getline(cin, value);
    return value;
}

void printHeader(const string& title) {
    cout << "\n" << MAGENTA << string(74, '=') << "\n";
    cout << CYAN << " " << title << MAGENTA << "\n";
    cout << string(74, '=') << RESET << "\n";
}
}

int main() {
    TrainRegistry railway;
    bool canUndo = false;
    bool canRedo = false;
    const string undoFile = "undo_checkpoint.state";
    const string redoFile = "redo_checkpoint.state";

    auto checkpoint = [&]() {
        railway.saveSystemState(undoFile);
        canUndo = true;
        canRedo = false;
    };

    int choice = -1;
    while (choice != 0) {
        printHeader("THE IRON NEXUS - INTERACTIVE CLI");
        cout << " 1. Train Registry\n";
        cout << " 2. Coach Management\n";
        cout << " 3. Railway Network\n";
        cout << " 4. Seat Management\n";
        cout << " 5. Logging\n";
        cout << " 6. Persistence & Files\n";
        cout << " 7. Undo / Redo\n";
        cout << " 0. Exit\n";

        choice = readInt("\nChoose module: ");

        if (choice == 1) {
            printHeader("TRAIN REGISTRY");
            cout << " 1. Register Train\n";
            cout << " 2. Decommission Train\n";
            cout << " 3. Display Registry\n";
            int sub = readInt("Choose: ");
            if (sub == 1) {
                checkpoint();
                string id = readLine("Train ID: ");
                string name = readLine("Train Name: ");
                railway.registerTrain(id, name);
            } else if (sub == 2) {
                checkpoint();
                string id = readLine("Train ID: ");
                railway.decommissionTrain(id);
            } else if (sub == 3) {
                railway.displayRegistry();
            }
        } else if (choice == 2) {
            printHeader("COACH MANAGEMENT");
            cout << " 1. Add Coach\n";
            cout << " 2. Remove Coach\n";
            cout << " 3. Reverse Train\n";
            cout << " 4. Display Coaches\n";
            int sub = readInt("Choose: ");
            if (sub == 1) {
                checkpoint();
                string tid = readLine("Train ID: ");
                string cid = readLine("Coach ID: ");
                string cclass = readLine("Coach Class: ");
                int t = readInt("1=Front, 2=End, 3=Position: ");
                if (t == 1) railway.addCoachAtFront(tid, cid, cclass);
                else if (t == 2) railway.addCoachAtEnd(tid, cid, cclass);
                else if (t == 3) {
                    int pos = readInt("Position (1-based): ");
                    railway.addCoachAtPosition(tid, pos, cid, cclass);
                } else {
                    cout << RED << "   [!] Invalid add type.\n" << RESET;
                }
            } else if (sub == 2) {
                checkpoint();
                string tid = readLine("Train ID: ");
                string cid = readLine("Coach ID: ");
                railway.removeCoach(tid, cid);
            } else if (sub == 3) {
                checkpoint();
                string tid = readLine("Train ID: ");
                railway.reverseTrain(tid);
            } else if (sub == 4) {
                string tid = readLine("Train ID: ");
                int dir = readInt("1=Forward, 0=Reverse: ");
                railway.displayTrainCoaches(tid, dir == 1);
            }
        } else if (choice == 3) {
            printHeader("RAILWAY NETWORK");
            cout << " 1. Add Station\n";
            cout << " 2. Add Route\n";
            cout << " 3. Remove Station\n";
            cout << " 4. Remove Route\n";
            cout << " 5. Display Network\n";
            cout << " 6. Shortest Path\n";
            int sub = readInt("Choose: ");
            if (sub == 1) {
                checkpoint();
                string sid = readLine("Station ID: ");
                string sname = readLine("Station Name: ");
                railway.addStation(sid, sname);
            } else if (sub == 2) {
                checkpoint();
                string from = readLine("From Station: ");
                string to = readLine("To Station: ");
                int d = readInt("Distance: ");
                int t = readInt("Travel Time: ");
                railway.addRoute(from, to, d, t);
            } else if (sub == 3) {
                checkpoint();
                string sid = readLine("Station ID: ");
                railway.removeStation(sid);
            } else if (sub == 4) {
                checkpoint();
                string from = readLine("From Station: ");
                string to = readLine("To Station: ");
                railway.removeRoute(from, to);
            } else if (sub == 5) {
                railway.displayNetwork();
            } else if (sub == 6) {
                string from = readLine("From Station: ");
                string to = readLine("To Station: ");
                int mode = readInt("1=Distance, 0=Travel Time: ");
                railway.findShortestPath(from, to, mode == 1);
            }
        } else if (choice == 4) {
            printHeader("SEAT MANAGEMENT");
            cout << " 1. Initialize Seats\n";
            cout << " 2. Book Seat\n";
            cout << " 3. Cancel Seat\n";
            cout << " 4. Check Seat\n";
            cout << " 5. Remove Seat (structural delete)\n";
            cout << " 6. Display Seats\n";
            int sub = readInt("Choose: ");
            if (sub == 1) {
                checkpoint();
                int n = readInt("Total Seats: ");
                railway.initializeSeats(n);
            } else if (sub == 2) {
                checkpoint();
                int s = readInt("Seat Number: ");
                railway.bookSeat(s);
            } else if (sub == 3) {
                checkpoint();
                int s = readInt("Seat Number: ");
                railway.cancelSeat(s);
            } else if (sub == 4) {
                int s = readInt("Seat Number: ");
                railway.checkSeatStatus(s);
            } else if (sub == 5) {
                checkpoint();
                int s = readInt("Seat Number: ");
                railway.removeSeat(s);
            } else if (sub == 6) {
                int t = readInt("1=All, 2=Available, 3=Booked: ");
                if (t == 1) railway.displayAllSeats();
                else if (t == 2) railway.displayAvailableSeats();
                else if (t == 3) railway.displayBookedSeats();
            }
        } else if (choice == 5) {
            printHeader("LOGGING");
            cout << " 1. Display Operation Log\n";
            cout << " 2. Validate Log Consistency\n";
            cout << " 3. Save Log to File\n";
            int sub = readInt("Choose: ");
            if (sub == 1) railway.displayOperationLog();
            else if (sub == 2) railway.validateLogConsistency();
            else if (sub == 3) {
                string f = readLine("Log filename: ");
                railway.saveLogToFile(f);
            }
        } else if (choice == 6) {
            printHeader("PERSISTENCE & TREE FILES");
            cout << " 1. Save System State\n";
            cout << " 2. Load System State\n";
            cout << " 3. Save Train AVL Tree\n";
            cout << " 4. Save Seat BST Tree\n";
            int sub = readInt("Choose: ");
            if (sub == 1) {
                string f = readLine("State filename: ");
                railway.saveSystemState(f);
            } else if (sub == 2) {
                string f = readLine("State filename: ");
                railway.loadSystemState(f);
            } else if (sub == 3) {
                string f = readLine("Tree filename: ");
                railway.saveTrainTreeToFile(f);
            } else if (sub == 4) {
                string f = readLine("Tree filename: ");
                railway.saveSeatTreeToFile(f);
            }
        } else if (choice == 7) {
            printHeader("UNDO / REDO");
            cout << " 1. Undo (Single-Step)\n";
            cout << " 2. Redo (Single-Step)\n";
            int sub = readInt("Choose: ");
            if (sub == 1) {
            if (!canUndo) {
                cout << YELLOW << "   [!] No undo checkpoint available.\n" << RESET;
            } else {
                railway.saveSystemState(redoFile);
                if (railway.loadSystemState(undoFile)) {
                    canRedo = true;
                    canUndo = false;
                }
            }
            } else if (sub == 2) {
            if (!canRedo) {
                cout << YELLOW << "   [!] No redo checkpoint available.\n" << RESET;
            } else {
                railway.saveSystemState(undoFile);
                if (railway.loadSystemState(redoFile)) {
                    canUndo = true;
                    canRedo = false;
                }
            }
            }
        } else if (choice != 0) {
            cout << RED << "   [!] Invalid choice.\n" << RESET;
        }
    }

    return 0;
}
