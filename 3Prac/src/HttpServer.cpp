#include "HttpServer.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <iostream>
#include <sstream>

using namespace std;

HttpServer::HttpServer(int port) : port(port), serverSocket(-1), running(false) {
}

HttpServer::~HttpServer() {
    stop();
}

void HttpServer::addRoute(const string& method, const string& path, RouteHandler handler) {
    routes.push_back({method, path, handler});
}

void HttpServer::start() {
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
    cout << "HTTP Server started on port " << port << endl;
    cout << "Waiting for connections..." << endl;

    acceptConnections();
}

void HttpServer::acceptConnections() {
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

        clientThreads.push_back(thread(&HttpServer::handleClient, this, clientSocket));
        clientThreads.back().detach();
    }
}

void HttpServer::handleClient(int clientSocket) {
    char buffer[8192];
    memset(buffer, 0, sizeof(buffer));

    int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
    if (bytesReceived <= 0) {
        close(clientSocket);
        return;
    }

    string rawRequest(buffer, bytesReceived);
    HttpRequest request = parseRequest(rawRequest);
    HttpResponse response;

    cout << request.method << " " << request.path << endl;

    RouteHandler handler = findHandler(request.method, request.path);
    if (handler) {
        try {
            handler(request, response);
        } catch (const exception& e) {
            response.setStatus(500, "Internal Server Error");
            response.setJson("{\"error\": \"" + string(e.what()) + "\"}");
        } catch (...) {
            response.setStatus(500, "Internal Server Error");
            response.setJson("{\"error\": \"Unknown error\"}");
        }
    } else {
        response.setStatus(404, "Not Found");
        response.setJson("{\"error\": \"Route not found\"}");
    }

    string responseStr = buildResponse(response);
    send(clientSocket, responseStr.c_str(), responseStr.length(), 0);
    close(clientSocket);
}

HttpRequest HttpServer::parseRequest(const string& rawRequest) {
    HttpRequest request;
    istringstream stream(rawRequest);
    string line;

    if (getline(stream, line)) {
        istringstream firstLine(line);
        string fullPath;
        firstLine >> request.method >> fullPath;

        size_t queryPos = fullPath.find('?');
        if (queryPos != string::npos) {
            request.path = fullPath.substr(0, queryPos);
            string query = fullPath.substr(queryPos + 1);
            stringstream queryStream(query);
            string pair;
            while (getline(queryStream, pair, '&')) {
                size_t eqPos = pair.find('=');
                if (eqPos != string::npos) {
                    request.queryParams[pair.substr(0, eqPos)] = pair.substr(eqPos + 1);
                } else {
                    request.queryParams[pair] = "";
                }
            }
        } else {
            request.path = fullPath;
        }
    }

    
    while (getline(stream, line) && line != "\r" && !line.empty()) {
        if (line.back() == '\r') {
            line.pop_back();
        }
        size_t colonPos = line.find(':');
        if (colonPos != string::npos) {
            string key = line.substr(0, colonPos);
            string value = line.substr(colonPos + 1);
            
            size_t start = value.find_first_not_of(" \t");
            if (start != string::npos) {
                value = value.substr(start);
            }
            request.headers[key] = value;
        }
    }

    
    stringstream bodyStream;
    while (getline(stream, line)) {
        bodyStream << line;
    }
    request.body = bodyStream.str();

    return request;
}

string HttpServer::buildResponse(const HttpResponse& response) {
    stringstream ss;
    ss << "HTTP/1.1 " << response.statusCode << " " << response.statusText << "\r\n";
    
    for (Map::Iterator it = response.headers.begin(); it != response.headers.end(); ++it) {
        ss << it->key << ": " << it->value << "\r\n";
    }
    
    ss << "Content-Length: " << response.body.length() << "\r\n";
    ss << "Connection: close\r\n";
    ss << "\r\n";
    ss << response.body;
    
    return ss.str();
}

RouteHandler HttpServer::findHandler(const string& method, const string& path) {
    for (const auto& route : routes) {
        if (route.method == method && route.path == path) {
            return route.handler;
        }
    }
    return nullptr;
}

void HttpServer::stop() {
    if (running) {
        running = false;
        if (serverSocket != -1) {
            close(serverSocket);
            serverSocket = -1;
        }
        cout << "HTTP Server stopped" << endl;
    }
}
