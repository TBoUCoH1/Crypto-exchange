#include "Database.h"
#include "Server.h"

#include <iostream>
#include <csignal>

using namespace std;

Server* globalServer = nullptr;

void signalHandler(int signum) {
    cout << "\nInterrupt signal (" << signum << ") received. Shutting down..." << endl;
    if (globalServer) {
        globalServer->stop();
    }
    exit(signum);
}

int main() {
    try {
        Database db("schema.json");

        Server server(7432, &db);
        globalServer = &server;

        signal(SIGINT, signalHandler);

        cout << "\nDatabase server starting...\n" << endl;
        server.start();

    } catch (const char* e) {
        cerr << "Error: " << e << endl;
        return 1;
    } catch (...) {
        cerr << "Unknown error occurred" << endl;
        return 1;
    }

    return 0;
}
