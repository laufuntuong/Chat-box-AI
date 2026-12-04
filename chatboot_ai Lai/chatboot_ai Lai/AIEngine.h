#pragma once
#include <string>
#include "ChatMessage.h"
#include <vector>
struct llama_model;
struct llama_context;
class AIEngine
{
private:
    llama_model* model;
    llama_context* context;
    std::string currentModel;
    bool backendLoaded;

public:
    AIEngine();
    ~AIEngine();

    bool loadModel(std::string modelPath);
    bool changeModel(std::string modelPath);
    bool isModelLoaded();

    std::string chat(
        std::string prompt,
        const std::vector<ChatMessage>& history
    );

    std::string getCurrentModel();
    void unloadModel();
};