#include "../include/WebServer.h"

WebServer::WebServer(const char *port, const char *document_root)
    : port(port), document_root(document_root), ctx(nullptr) {}

WebServer::~WebServer()
{
    stop();
}

bool WebServer::start()
{
    const char *options[] = {"document_root", document_root, "listening_ports", port, 0};
    ctx = mg_start(NULL, 0, options);
    return ctx != nullptr;
}

void WebServer::stop()
{
    if (ctx)
    {
        mg_stop(ctx);
        ctx = nullptr;
    }
}
