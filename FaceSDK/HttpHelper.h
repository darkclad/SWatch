// HttpHelper.h - Simple HTTP client using WinHTTP
// Shared between main app and face plugins
#pragma once

#include <windows.h>
#include <winhttp.h>
#include <string>

#pragma comment(lib, "winhttp.lib")

class CHttpHelper
{
public:
    // Perform a simple GET request and return the response body
    // Returns empty string on failure
    static std::string HttpGet(const wchar_t* szUrl)
    {
        std::string strResult;

        // Parse the URL
        URL_COMPONENTS urlComp = { 0 };
        urlComp.dwStructSize = sizeof(urlComp);

        wchar_t szHostName[256] = { 0 };
        wchar_t szUrlPath[2048] = { 0 };

        urlComp.lpszHostName = szHostName;
        urlComp.dwHostNameLength = _countof(szHostName);
        urlComp.lpszUrlPath = szUrlPath;
        urlComp.dwUrlPathLength = _countof(szUrlPath);

        if (!WinHttpCrackUrl(szUrl, 0, 0, &urlComp))
        {
            return strResult;
        }

        // Open session
        HINTERNET hSession = WinHttpOpen(L"SWatch/1.0",
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME,
            WINHTTP_NO_PROXY_BYPASS, 0);

        if (!hSession)
        {
            return strResult;
        }

        // Connect to server
        HINTERNET hConnect = WinHttpConnect(hSession, szHostName,
            urlComp.nPort, 0);

        if (hConnect)
        {
            // Create request
            DWORD dwFlags = (urlComp.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
            HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET",
                szUrlPath, nullptr, WINHTTP_NO_REFERER,
                WINHTTP_DEFAULT_ACCEPT_TYPES, dwFlags);

            if (hRequest)
            {
                // Send request
                if (WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                    WINHTTP_NO_REQUEST_DATA, 0, 0, 0))
                {
                    // Receive response
                    if (WinHttpReceiveResponse(hRequest, nullptr))
                    {
                        // Read data
                        DWORD dwSize = 0;
                        DWORD dwDownloaded = 0;
                        char* pszBuffer = nullptr;

                        do
                        {
                            dwSize = 0;
                            if (!WinHttpQueryDataAvailable(hRequest, &dwSize))
                            {
                                break;
                            }

                            if (dwSize == 0)
                            {
                                break;
                            }

                            pszBuffer = new char[dwSize + 1];
                            if (!pszBuffer)
                            {
                                break;
                            }

                            ZeroMemory(pszBuffer, dwSize + 1);

                            if (WinHttpReadData(hRequest, pszBuffer, dwSize, &dwDownloaded))
                            {
                                strResult.append(pszBuffer, dwDownloaded);
                            }

                            delete[] pszBuffer;
                            pszBuffer = nullptr;

                        } while (dwSize > 0);
                    }
                }
                WinHttpCloseHandle(hRequest);
            }
            WinHttpCloseHandle(hConnect);
        }
        WinHttpCloseHandle(hSession);

        return strResult;
    }

    // Extract a JSON object by name - returns the content between { }
    // For example, GetJsonObject(json, "current") returns the content of "current": {...}
    static std::string GetJsonObject(const std::string& json, const char* objectName)
    {
        std::string searchKey = "\"";
        searchKey += objectName;
        searchKey += "\"";

        size_t pos = json.find(searchKey);
        if (pos == std::string::npos)
        {
            return "";
        }

        // Find the colon
        pos = json.find(':', pos + searchKey.length());
        if (pos == std::string::npos)
        {
            return "";
        }

        // Skip whitespace
        pos++;
        while (pos < json.length() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\n' || json[pos] == '\r'))
        {
            pos++;
        }

        if (pos >= json.length() || json[pos] != '{')
        {
            return "";
        }

        // Find matching closing brace
        int braceCount = 1;
        size_t startPos = pos + 1;
        pos++;
        while (pos < json.length() && braceCount > 0)
        {
            if (json[pos] == '{')
                braceCount++;
            else if (json[pos] == '}')
                braceCount--;
            pos++;
        }

        if (braceCount != 0)
        {
            return "";
        }

        // Return content between braces (including braces for valid JSON)
        return "{" + json.substr(startPos, pos - startPos - 1) + "}";
    }

    // Simple JSON value extraction (for basic use without a full JSON parser)
    // Finds "key": value or "key": "value" and returns the value
    static std::string GetJsonValue(const std::string& json, const char* key)
    {
        std::string searchKey = "\"";
        searchKey += key;
        searchKey += "\"";

        size_t pos = json.find(searchKey);
        if (pos == std::string::npos)
        {
            return "";
        }

        // Find the colon
        pos = json.find(':', pos + searchKey.length());
        if (pos == std::string::npos)
        {
            return "";
        }

        // Skip whitespace
        pos++;
        while (pos < json.length() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\n' || json[pos] == '\r'))
        {
            pos++;
        }

        if (pos >= json.length())
        {
            return "";
        }

        std::string result;

        if (json[pos] == '"')
        {
            // String value
            pos++;
            size_t endPos = json.find('"', pos);
            if (endPos != std::string::npos)
            {
                result = json.substr(pos, endPos - pos);
            }
        }
        else
        {
            // Number or other value - read until comma, }, or ]
            size_t endPos = pos;
            while (endPos < json.length() &&
                json[endPos] != ',' &&
                json[endPos] != '}' &&
                json[endPos] != ']' &&
                json[endPos] != '\n' &&
                json[endPos] != '\r')
            {
                endPos++;
            }
            result = json.substr(pos, endPos - pos);

            // Trim whitespace
            while (!result.empty() && (result.back() == ' ' || result.back() == '\t'))
            {
                result.pop_back();
            }
        }

        return result;
    }

    // Convert string to double
    static double StringToDouble(const std::string& str)
    {
        if (str.empty())
        {
            return 0.0;
        }
        return atof(str.c_str());
    }

    // Convert string to int
    static int StringToInt(const std::string& str)
    {
        if (str.empty())
        {
            return 0;
        }
        return atoi(str.c_str());
    }
};
