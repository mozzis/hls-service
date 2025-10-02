
#ifndef WEBSERVER_H
#define WEBSERVER_H

#include "civetweb.h"

class WebServer {
public:
    WebServer(const char* port, const char* document_root);
    ~WebServer();

    bool start();
    void stop();

private:
    const char* port;
    const char* document_root;
    struct mg_context *ctx;
};

#endif // WEBSERVER_H
