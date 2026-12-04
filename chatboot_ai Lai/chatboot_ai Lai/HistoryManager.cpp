
#include "HistoryManager.h"

#include <iostream>
#include <fstream>
#include <filesystem>
#include <nlohmann/json.hpp>

using namespace std;
namespace fs = std::filesystem;
using json = nlohmann::json;

// Them tin nhan
void HistoryManager::addMessage(string role, string content)
{
    ChatMessage msg;

    msg.role = role;
    msg.content = content;

    messages.push_back(msg);
}

// Luu lich su vao file JSON
void HistoryManager::saveHistory(string filename)
{
    try
    {
        // Tao thu muc neu chua co
        fs::path filePath(filename);

        if (!filePath.parent_path().empty())
        {
            fs::create_directories(filePath.parent_path());
        }

        json data;
        data["messages"] = json::array();

        for (size_t i = 0; i < messages.size(); i++)
        {
            json item;

            item["role"] = messages[i].role;
            item["content"] = messages[i].content;

            data["messages"].push_back(item);
        }

        ofstream file(filename);

        if (!file.is_open())
        {
            cout << "Khong the mo file de luu!\n";
            return;
        }

        file << data.dump(4);
        file.close();

        cout << "Da luu lich su thanh cong!\n";
    }
    catch (const exception& e)
    {
        cout << "Loi luu JSON: " << e.what() << endl;
    }
}

// Doc lich su tu file JSON
void HistoryManager::loadHistory(string filename)
{
    ifstream file(filename);

    if (!file.is_open())
    {
        cout << "Chua co file lich su!\n";
        return;
    }

    try
    {
        json data;
        file >> data;

        if (!data.is_object() ||
            !data.contains("messages") ||
            !data["messages"].is_array())
        {
            cout << "File JSON khong hop le!\n";
            return;
        }

        vector<ChatMessage> temp;

        for (const auto& item : data["messages"])
        {
            if (!item.is_object() ||
                !item.contains("role") ||
                !item.contains("content") ||
                !item["role"].is_string() ||
                !item["content"].is_string())
            {
                cout << "Tin nhan khong hop le!\n";
                return;
            }

            ChatMessage msg;

            msg.role = item["role"].get<string>();
            msg.content = item["content"].get<string>();

            temp.push_back(msg);
        }

        messages = temp;

        cout << "Da tai lich su thanh cong!\n";
    }
    catch (const exception& e)
    {
        cout << "Loi doc JSON: " << e.what() << endl;
    }

    file.close();
}

// Hien thi lich su
void HistoryManager::showHistory()
{
    if (messages.empty())
    {
        cout << "Chua co lich su tro chuyen!\n";
        return;
    }

    cout << "\n===== LICH SU TRO CHUYEN =====\n";

    for (size_t i = 0; i < messages.size(); i++)
    {
        if (messages[i].role == "user")
            cout << "Ban: ";
        else
            cout << "AI: ";

        cout << messages[i].content << endl;
    }
}

// Lay danh sach tin nhan
const vector<ChatMessage>& HistoryManager::getMessages() const
{
    return messages;
}



// Xoa lich su tro chuyen
void HistoryManager::clearHistory()
{
    messages.clear();

    saveHistory("history/chat_history.json");

    cout << "Da xoa lich su tro chuyen!\n";
}

