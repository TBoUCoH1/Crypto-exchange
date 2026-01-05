#include <iostream>
#include <string>
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

using namespace std;

int main(int argc, char* argv[]) {
    string host = "127.0.0.1";
    int port = 7432;

    if (argc >= 2) {
        host = argv[1];
    }
    if (argc >= 3) {
        port = atoi(argv[2]);
    }

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) {
        cerr << "Could not create socket" << endl;
        return 1;
    }

    struct sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);

    if (inet_pton(AF_INET, host.c_str(), &serverAddr.sin_addr) <= 0) {
        cerr << "Invalid address" << endl;
        return 1;
    }

    if (connect(sock, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        cerr << "Connection failed" << endl;
        return 1;
    }

    cout << "Connected to " << host << ":" << port << endl;
    cout << "Type SQL queries (or 'exit' to quit):\n" << endl;

    string query;
    char buffer[4096];

    while (true) {
        cout << "SQL> ";
        getline(cin, query);

        if (query.empty()) {
            continue;
        }

        if (send(sock, query.c_str(), query.length(), 0) < 0) {
            cerr << "Send failed" << endl;
            break;
        }

        if (query == "exit" || query == "quit") {
            break;
        }

        memset(buffer, 0, sizeof(buffer));
        int bytesReceived = recv(sock, buffer, sizeof(buffer) - 1, 0);

        if (bytesReceived <= 0) {
            cout << "Server disconnected" << endl;
            break;
        }

        cout << buffer << endl;
    }

    close(sock);
    cout << "Disconnected from server" << endl;

    return 0;
}
