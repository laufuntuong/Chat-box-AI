#pragma once

#ifndef CHATMESSAGE_H
#define CHATMESSAGE_H

#include <string>
using namespace std;

struct ChatMessage
{
    string role;       // user hoặc assistant
    string content;    // Nội dung tin nhắn
};

#endif
