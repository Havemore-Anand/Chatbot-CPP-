#include <iostream>
#include <string>
#include <fstream>
#include <curl/curl.h>
#include "json.hpp"
using namespace std;
using json = nlohmann::json;

string getAPIKey()
{
    ifstream file("config.txt");
    if (!file.is_open())
    {
        cerr << "Error: Could not open config.txt" << endl;
        return "";
    }

    string line;
    getline(file, line);
    file.close();

    size_t pos = line.find('=');
    if (pos == string::npos) // string::npos means 'not found', special value returned when find() fails
    {
        cerr << "Error: Invalid config format. Expected 'API_KEY=..." << endl;
        return "";
    }

    string key = line.substr(pos + 1); // removes "API_KEY="
    return key;
}

size_t WriteCallBack(void *contents, size_t size, size_t nmemb, string *response)
{
    size_t realsize = size * nmemb;

    response->append(static_cast<char *>(contents), realsize);
    return realsize;
}

int main()
{
    CURL *curl;
    CURLcode result;
    string response;
    curl = curl_easy_init();
    if (curl)
    {
        string api_url = "https://generativelanguage.googleapis.com/v1beta/models/gemini-2.5-pro:generateContent?key=" + getAPIKey();

        struct curl_slist *headers = NULL;
        headers = curl_slist_append(headers, "Content-Type: application/json");

        while (true)
        {
            cout << "\nYou : ";
            string userInput;
            getline(cin, userInput);
            if (userInput == "exit" || userInput == "quit")
                break;
            // create json bodyc
            json body = {
                {"contents", json::array({{{"parts", json::array({{{"text", userInput}}})}}})}};

            string jsonData = body.dump(); // convert to string for libcurl
            response.clear();

            curl_easy_setopt(curl, CURLOPT_URL, api_url.c_str());
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonData.c_str());
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallBack);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

            // curl_easy_perform(curl);
            result = curl_easy_perform(curl);

            if (result != CURLE_OK)
            {
                cerr << "CURL error : " << curl_easy_strerror(result) << endl;
                continue;
            }
            /*    else {
                    cout << "The Response : \n" << response << endl;*/

            try
            {
                json jsonResponse = json::parse(response);
                string reply = jsonResponse["candidates"][0]["content"]["parts"][0]["text"];
                cout << "\nChatbot: " << reply << endl;
            }
            catch (exception &e)
            {
                cerr << "Failed to parse response: " << e.what() << endl;
                cerr << "Raw response : " << response << endl;
            }
        }
        curl_easy_cleanup(curl);
        curl_slist_free_all(headers);
    }
    else
        cerr << "Failed to intialize cURL" << endl;

    return 0;
}
