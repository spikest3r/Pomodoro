// Telemetry sender
// olehsheremeta.com 2026
// Sends ping with name of the entry to track count of events

#include <windows.h>
#include <wininet.h>
#include <string>

#pragma comment(lib, "wininet.lib")

void SendAnalyticsPing(std::string data, std::string notify)
{
    std::string host = "analytics.olehsheremeta.com";
    std::string path = "/";

    std::string json = "{\"name\":\"pomodoro_v1.2_" + data + "\", \"notify\":" + notify +"}";

    HINTERNET hInternet = InternetOpenA("AnalyticsTracker_v1", INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0);
    if (!hInternet) return;

    HINTERNET hConnect = InternetConnectA(
        hInternet,
        host.c_str(),
        INTERNET_DEFAULT_HTTPS_PORT,
        NULL,
        NULL,
        INTERNET_SERVICE_HTTP,
        0,
        0
        );

    if (!hConnect) {
        InternetCloseHandle(hInternet);
        return;
    }

    HINTERNET hRequest = HttpOpenRequestA(
        hConnect,
        "POST",
        path.c_str(),
        NULL,
        NULL,
        NULL,
        INTERNET_FLAG_SECURE | INTERNET_FLAG_RELOAD,
        0
        );

    if (!hRequest) {
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
        return;
    }

    const char* headers = "Content-Type: application/json\r\nOrigin: https://olehsheremeta.com\r\n";

    BOOL result = HttpSendRequestA(
        hRequest,
        headers,
        strlen(headers),
        (LPVOID)json.c_str(),
        json.length()
        );

    DWORD statusCode = 0;
    DWORD statusCodeSize = sizeof(statusCode);
    if (result) {
        if (HttpQueryInfoA(hRequest, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &statusCode, &statusCodeSize, NULL)) {
            char buf[64];
            sprintf_s(buf, "Received HTTP status code: %lu\n", statusCode);
            OutputDebugStringA(buf);
        } else {
            OutputDebugStringA("Failed to query HTTP status code.\n");
        }
    } else {
        OutputDebugStringA("HttpSendRequestA failed.\n");
    }

    InternetCloseHandle(hRequest);
    InternetCloseHandle(hConnect);
    InternetCloseHandle(hInternet);
}
