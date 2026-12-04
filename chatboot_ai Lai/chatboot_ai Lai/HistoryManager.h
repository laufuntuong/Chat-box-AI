#pragma once

#ifndef HISTORYMANAGER_H
#define HISTORYMANAGER_H
#include <iostream>
#include "ChatMessage.h"
#include <vector>
#include <string>

using namespace std;

class HistoryManager
{
private:
    vector<ChatMessage> messages;

public:
    void addMessage(string role, string content);

    void saveHistory(string filename);

    void loadHistory(string filename);

    void showHistory();

    const vector<ChatMessage>& getMessages() const;
    void clearHistory();
};

#endif
