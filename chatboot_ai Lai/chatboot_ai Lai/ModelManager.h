#pragma once
#ifndef MODELMANAGER_H
#define MODELMANAGER_H

#include <string>
#include <vector>
using namespace std;

class ModelManager
{
private:
    vector<string> models;
    string currentModel;

public:
    void scanModels(string folder);
    void showModels();
    bool selectModel(int index);

    string getCurrentModel();
    string getModelPath(int index);
    void setCurrentModel(string path);

    // Luu va khoi phuc model da chon
    bool saveCurrentModel(string filename);
    bool loadCurrentModel(string filename);
};

#endif