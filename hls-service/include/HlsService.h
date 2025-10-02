#ifndef HLS_SERVICE_H
#define HLS_SERVICE_H

#ifdef _WIN32
#define HLS_SERVICE_API __declspec(dllexport)
#else
#define HLS_SERVICE_API
#endif

extern "C" {

HLS_SERVICE_API int StartWebServer(const char* port, const char* document_root);
HLS_SERVICE_API int StopWebServer();
HLS_SERVICE_API int StartStream(const char *uri);
HLS_SERVICE_API int StopStream(int servnum);

}

#endif // HLS_SERVICE_H
