#include "Server.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <iostream>
#include <sstream>

using namespace std;

Server::Server(int port, Database* database) 
    : port(port), serverSocket(-1), running(false), db(database) {
}

Server::~Server() {
    stop();
}

void Server::start() {
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == -1) {
        cerr << "Failed to create socket" << endl;
        return;
    }

    int opt = 1;
    if (setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        cerr << "Setsockopt failed" << endl;
        close(serverSocket);
        return;
    }

    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port);

    if (bind(serverSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        cerr << "Bind failed on port " << port << endl;
        close(serverSocket);
        return;
    }

    if (listen(serverSocket, 10) < 0) {
        cerr << "Listen failed" << endl;
        close(serverSocket);
        return;
    }

    running = true;
    cout << "Server started on port " << port << endl;
    cout << "Waiting for connections..." << endl;

    acceptConnections();
}

void Server::acceptConnections() {
    while (running) {
        struct sockaddr_in clientAddr;
        socklen_t clientAddrLen = sizeof(clientAddr);

        int clientSocket = accept(serverSocket, (struct sockaddr*)&clientAddr, &clientAddrLen);

        if (clientSocket < 0) {
            if (running) {
                cerr << "Accept failed" << endl;
            }
            continue;
        }

        cout << "New client connected from " 
             << inet_ntoa(clientAddr.sin_addr) << ":" 
             << ntohs(clientAddr.sin_port) << endl;

        clientThreads.push_back(thread(&Server::handleClient, this, clientSocket));
        clientThreads.back().detach();
    }
}

void Server::handleClient(int clientSocket) {
    char buffer[4096];

    while (true) {
        memset(buffer, 0, sizeof(buffer));

        int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

        if (bytesReceived <= 0) {
            cout << "Client disconnected" << endl;
            break;
        }

        string query(buffer, bytesReceived);
        query.erase(query.find_last_not_of("\n\r") + 1);

        cout << "Received query: " << query << endl;

        if (query == "exit" || query == "quit") {
            string response = "Goodbye!\n";
            send(clientSocket, response.c_str(), response.length(), 0);
            break;
        }

        string result = executeQueryAndGetResult(query);
        send(clientSocket, result.c_str(), result.length(), 0);
    }

    close(clientSocket);
}

string Server::executeQueryAndGetResult(const string& query) {
    stringstream ss;
    lock_guard<mutex> lock(cout_redirect_mutex);

    streambuf* oldCoutBuf = cout.rdbuf();
    streambuf* oldCerrBuf = cerr.rdbuf();
    cout.rdbuf(ss.rdbuf());
    cerr.rdbuf(ss.rdbuf());

    try {
        db->executeQuery(query);
    } catch (const char* e) {
        ss << "Error: " << e << endl;
    } catch (...) {
        ss << "Unknown error occurred" << endl;
    }

    cout.rdbuf(oldCoutBuf);
    cerr.rdbuf(oldCerrBuf);

    string result = ss.str();
    if (result.empty()) {
        result = "Query executed successfully\n";
    }
    return result;
}

void Server::stop() {
    if (running) {
        running = false;
        if (serverSocket != -1) {
            close(serverSocket);
            serverSocket = -1;
        }
        cout << "Server stopped" << endl;
    }
}
