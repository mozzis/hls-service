#include "../include/HlsService.h"
#include "../include/WebServer.h"
#include <iostream>
#include <gst/gst.h>
#include <map>
#include <string>
#include <thread>
#include <filesystem>

// Forward-declare hook that will be called for each outgoing video buffer.
// You can modify this function to process/alter frames in-place.
static void need_Frames(GstBuffer *buffer, GstCaps *caps);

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
        "videotestsrc name=vsrc is-live=true ! x264enc ! mpegtsmux ! hlssink playlist-root=http://localhost:8080/hls/%s"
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

    // Install a pad probe on the videotestsrc src pad so we can inspect/modify each buffer
    // The videotestsrc element was named "vsrc" in the pipeline string.
    GstElement *vsrc = gst_bin_get_by_name(GST_BIN(pipeline), "vsrc");
    if (vsrc) {
        GstPad *srcpad = gst_element_get_static_pad(vsrc, "src");
        if (srcpad) {
            gst_pad_add_probe(srcpad, GST_PAD_PROBE_TYPE_BUFFER,
                +[](GstPad *pad, GstPadProbeInfo *info, gpointer user_data) -> GstPadProbeReturn {
                    GstBuffer *buf = GST_PAD_PROBE_INFO_BUFFER(info);
                    if (!buf) return GST_PAD_PROBE_OK;

                    /* make buffer writable so we can modify it in-place */
                          GstBuffer *wbuf = gst_buffer_make_writable(buf);
                          if (!wbuf) return GST_PAD_PROBE_OK;

                          /* get current caps for format information (may be null)
                              pass caps to need_Frames and allow it to modify the buffer */
                          GstCaps *caps = gst_pad_get_current_caps(pad);
                          // If the buffer pointer changed during make_writable, update the probe info
                  GstBuffer *orig_buf = GST_PAD_PROBE_INFO_BUFFER(info);
                  if (wbuf != orig_buf) {
                      /* GST_PAD_PROBE_INFO_DATA is assignable; assign the writable buffer
                         so downstream sees the modified buffer. */
                      GST_PAD_PROBE_INFO_DATA(info) = wbuf;
                  }
                          // Call the user-visible hook
                          // Note: need_Frames is defined below and can be modified by you
                          need_Frames(wbuf, caps);
                    if (caps) gst_caps_unref(caps);
                    return GST_PAD_PROBE_OK;
                },
                NULL, NULL);
            gst_object_unref(srcpad);
        }
        gst_object_unref(vsrc);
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

// Default need_Frames implementation: no-op that maps the buffer for writable access
static void need_Frames(GstBuffer *buffer, GstCaps *caps)
{
    // Example: map the buffer and optionally modify pixels. This is a no-op placeholder.
    GstMapInfo map;
    if (gst_buffer_map(buffer, &map, GST_MAP_READWRITE)) {
        // map.data contains the raw frame bytes; modify as needed here

        // For example: invert first byte (not meaningful for real video formats)
        // if (map.size > 0) map.data[0] = ~map.data[0];

        gst_buffer_unmap(buffer, &map);
    }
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
