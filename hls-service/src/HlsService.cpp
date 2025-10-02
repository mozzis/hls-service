#include "../include/HlsService.h"
#include "../include/WebServer.h"
#include <iostream>
#include <gst/gst.h>
#include <map>
#include <string>
#include <thread>
#include <filesystem>

static WebServer *web_server = nullptr;

struct ServerData
{
    GstElement *pipeline;
    GMainLoop *loop;
    std::thread *thread;
    std::string uri;
};

static std::map<int, ServerData> servers;
static int next_server_num = 1;

static void create_pipeline(int servnum, const char *uri)
{
    // Ensure the output directory exists so hlssink can write playlist and segments
    try {
        std::filesystem::path outdir = std::filesystem::path("hls") / uri;
        std::filesystem::create_directories(outdir);
    } catch (const std::exception &e) {
        std::cerr << "Failed to create hls output directory: " << e.what() << std::endl;
        return;
    }

    gchar *pipeline_str = g_strdup_printf(
        "videotestsrc is-live=true ! x264enc ! mpegtsmux ! hlssink playlist-root=http://localhost:8080/hls/%s"
        " location=./hls/%s/segment%%05d.ts playlist-location=./hls/%s/playlist.m3u8",
        uri, uri, uri);

    GError *error = NULL;
    GstElement *pipeline = gst_parse_launch(pipeline_str, &error);
    g_free(pipeline_str);

    if (error)
    {
        g_printerr("Failed to create pipeline: %s\n", error->message);
        g_error_free(error);
        return;
    }

    GMainLoop *loop = g_main_loop_new(NULL, FALSE);

    servers[servnum] = {pipeline, loop, nullptr, uri};

    auto thread_func = [](GMainLoop *loop)
    {
        g_main_loop_run(loop);
    };

    servers[servnum].thread = new std::thread(thread_func, loop);

    gst_element_set_state(pipeline, GST_STATE_PLAYING);
}

HLS_SERVICE_API int StartWebServer(const char* port, const char* document_root) {
    if (web_server) {
        return -1; // Already running
    }
    web_server = new WebServer(port, document_root);
    if (web_server->start()) {
        return 0;
    }
    delete web_server;
    web_server = nullptr;
    return -1;
}

HLS_SERVICE_API int StopWebServer() {
    if (!web_server) {
        return -1; // Not running
    }
    web_server->stop();
    delete web_server;
    web_server = nullptr;
    return 0;
}

HLS_SERVICE_API int StartStream(const char *uri)
{
    gst_init(NULL, NULL);

    // Check if URI is already in use
    for (const auto& server : servers) {
        if (server.second.uri == uri) {
            return -1; // URI already in use
        }
    }

    int servnum = 1;
    while (servers.count(servnum)) {
        servnum++;
    }

    create_pipeline(servnum, uri);
    std::cout << "Starting stream with URI: " << uri << std::endl;
    return servnum;
}

HLS_SERVICE_API int StopStream(int servnum)
{
    if (servers.find(servnum) == servers.end())
    {
        return -1;
    }

    ServerData &data = servers[servnum];

    gst_element_set_state(data.pipeline, GST_STATE_NULL);
    g_main_loop_quit(data.loop);
    data.thread->join();
    delete data.thread;
    g_main_loop_unref(data.loop);
    gst_object_unref(data.pipeline);
    servers.erase(servnum);

    std::cout << "Stopping stream: " << servnum << std::endl;
    return 0;
}
