#include <fstream>
#include "ModelManager.h"
#include <iostream>
#include <filesystem>

using namespace std;
namespace fs = std::filesystem;

// Quet thu muc tim model
void ModelManager::scanModels(string folder)
{
    models.clear();

    if (!fs::exists(folder))
    {
        cout << "Khong tim thay thu muc models!\n";
        return;
    }

    for (const auto& entry : fs::directory_iterator(folder))
    {
        if (entry.is_regular_file())
        {
            if (entry.path().extension() == ".gguf")
            {
                models.push_back(entry.path().string());
            }
        }
    }

    cout << "Da tim thay " << models.size()
        << " model AI.\n";
}

// Hien thi danh sach model
void ModelManager::showModels()
{
    if (models.empty())
    {
        cout << "Khong co model nao!\n";
        return;
    }

    cout << "\n===== DANH SACH MODEL =====\n";

    for (int i = 0; i < models.size(); i++)
    {
        cout << i + 1 << ". "
            << fs::path(models[i]).filename().string();

        if (models[i] == currentModel)
        {
            cout << " (Dang chon)";
        }

        cout << endl;
    }
}

// Chon model
bool ModelManager::selectModel(int index)
{
    if (index < 1 || index > models.size())
    {
        cout << "Lua chon khong hop le!\n";
        return false;
    }

    currentModel = models[index - 1];

    cout << "Da chon model: "
        << currentModel << endl;

    return true;
}

// Lay model hien tai
string ModelManager::getCurrentModel()
{
    return currentModel;
}
string ModelManager::getModelPath(int index)
{
    if (index < 1 ||
        index > static_cast<int>(models.size()))
    {
        return "";
    }

    return models[index - 1];
}

void ModelManager::setCurrentModel(string path)
{
    currentModel = path;
}
// Luu duong dan model hien tai vao file
bool ModelManager::saveCurrentModel(string filename)
{
    if (currentModel.empty())
        return false;

    fs::path filePath(filename);

    if (!filePath.parent_path().empty())
        fs::create_directories(filePath.parent_path());

    ofstream file(filename);

    if (!file.is_open())
    {
        cout << "Khong the luu model hien tai!\n";
        return false;
    }

    file << currentModel;
    file.close();

    return true;
}

// Doc lai model da chon tu lan chay truoc
bool ModelManager::loadCurrentModel(string filename)
{
    ifstream file(filename);

    if (!file.is_open())
        return false;

    string savedPath;
    getline(file, savedPath);
    file.close();

    if (savedPath.empty())
        return false;

    // Kiem tra model da luu co con trong danh sach khong
    for (const string& path : models)
    {
        if (path == savedPath)
        {
            currentModel = savedPath;
            return true;
        }
    }

    cout << "Model da luu khong con ton tai!\n";
    return false;
}