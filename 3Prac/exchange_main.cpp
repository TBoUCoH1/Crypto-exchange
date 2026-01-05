#include "Exchange.h"
#include <iostream>
#include <csignal>

using namespace std;

Exchange* globalExchange = nullptr;

void signalHandler(int signum) {
    cout << "\nInterrupt signal (" << signum << ") received. Shutting down..." << endl;
    if (globalExchange) {
        globalExchange->stop();
    }
    exit(signum);
}

int main() {
    try {
        cout << "=== Cryptocurrency Exchange ===" << endl;
        cout << "Loading configuration..." << endl;
        
        Exchange exchange("config.json");
        globalExchange = &exchange;

        signal(SIGINT, signalHandler);

        cout << "\nExchange starting...\n" << endl;
        exchange.start();

    } catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;
        return 1;
    } catch (const char* e) {
        cerr << "Error: " << e << endl;
        return 1;
    } catch (...) {
        cerr << "Unknown error occurred" << endl;
        return 1;
    }

    return 0;
}
