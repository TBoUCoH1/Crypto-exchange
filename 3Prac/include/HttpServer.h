#ifndef HTTPSERVER_H
#define HTTPSERVER_H

#include <string>
#include <functional>
#include <thread>
#include <vector>
#include "Map.h"

struct HttpRequest {
    std::string method;
    std::string path;
    Map headers;
    Map queryParams;
    std::string body;
};

struct HttpResponse {
    int statusCode;
    std::string statusText;
    Map headers;
    std::string body;
    
    HttpResponse() : statusCode(200), statusText("OK") {
        headers["Content-Type"] = "application/json";
    }
    
    void setJson(const std::string& json) {
        body = json;
        headers["Content-Type"] = "application/json";
    }
    
    void setStatus(int code, const std::string& text) {
        statusCode = code;
        statusText = text;
    }
};

typedef std::function<void(const HttpRequest&, HttpResponse&)> RouteHandler;

struct Route {
    std::string method;
    std::string path;
    RouteHandler handler;
};

class HttpServer {
public:
    HttpServer(int port);
    ~HttpServer();
    
    void addRoute(const std::string& method, const std::string& path, RouteHandler handler);
    void start();
    void stop();

private:
    int port;
    int serverSocket;
    bool running;
    std::vector<Route> routes;
    std::vector<std::thread> clientThreads;
    
    void acceptConnections();
    void handleClient(int clientSocket);
    HttpRequest parseRequest(const std::string& rawRequest);
    std::string buildResponse(const HttpResponse& response);
    RouteHandler findHandler(const std::string& method, const std::string& path);
};

#endif
