#define NOMINMAX
#include <iostream>
#include <string>
#include <limits>
#include <windows.h>
#include "HistoryManager.h"
#include "ModelManager.h"
#include "AIEngine.h"

using namespace std;

int main()
{
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    HistoryManager history;
    ModelManager model;
    AIEngine engine;

    int choice;

    // Tai lich su cu
    history.loadHistory("history/chat_history.json");

    // Tim model AI
    model.scanModels("models");

    // Khoi phuc model da chon tu lan chay truoc
    if (model.loadCurrentModel("config/current_model.txt"))
    {
        cout << "Dang khoi phuc model cu...\n";

        if (engine.changeModel(model.getCurrentModel()))
        {
            cout << "Khoi phuc model thanh cong!\n";
        }
        else
        {
            cout << "Khong the khoi phuc model cu!\n";
            model.setCurrentModel("");
        }
    }
    else
    {
        cout << "Chua co model duoc luu truoc do!\n";
    }

    do
    {
        cout << "\n================================\n";
        cout << "       CHATBOT AI OFFLINE\n";
        cout << "================================\n";

        cout << "Model hien tai: "
            << model.getCurrentModel() << endl;

        cout << "1. Chon model AI\n";
        cout << "2. Xem lich su tro chuyen\n";
        cout << "3. Chat voi AI\n";
        cout << "4. Xoa lich su tro chuyen\n";
        cout << "0. Thoat chuong trinh\n";

        cout << "Nhap lua chon: ";

        if (!(cin >> choice))
        {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            cout << "Vui long nhap so!\n";
            continue;
        }

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch (choice)
        {
        case 1:
        {
            model.showModels();

            int number;

            cout << "Chon model: ";

            if (!(cin >> number))
            {
                cin.clear();
                cin.ignore(
                    numeric_limits<streamsize>::max(), '\n'
                );

                cout << "Lua chon khong hop le!\n";
                break;
            }

            cin.ignore(
                numeric_limits<streamsize>::max(), '\n'
            );

            string path = model.getModelPath(number);

            if (path.empty())
            {
                cout << "Khong tim thay model!\n";
                break;
            }

            cout << "Dang nap model AI...\n";

            if (engine.changeModel(path))
            {
                // Chi cap nhat khi nap model thanh cong
                model.setCurrentModel(path);

                // Luu model de lan sau khoi dong lai
                if (model.saveCurrentModel("config/current_model.txt"))
                {
                    cout << "Da luu model hien tai!\n";
                }
                else
                {
                    cout << "Canh bao: Khong luu duoc model hien tai!\n";
                }

                cout << "Doi model thanh cong!\n";
                cout << "Nap model thanh cong!\n";
            }
            else
            {
                cout << "Khong nap duoc model!\n";
            }

            break;
        }

        case 2:
        {
            history.showHistory();
            break;
        }

        case 3:
        {
            if (!engine.isModelLoaded())
            {
                cout << "Ban chua nap model AI!\n";
                break;
            }

            cout << "\n===== CHAT AI OFFLINE =====\n";
            cout << "Nhap /exit de thoat chat.\n";

            string prompt;

            while (true)
            {
                cout << "\nBan: ";

                getline(cin, prompt);

                // Kiem tra lenh thoat chat
                if (prompt == "/exit" ||
                    prompt == "exit" ||
                    prompt == "EXIT" ||
                    prompt == "Exit")
                {
                    cout << "Da thoat chat!\n";
                    break;
                }

                if (prompt.empty())
                    continue;

                // Luu cau hoi
                history.addMessage("user", prompt);

                history.saveHistory("history/chat_history.json");

                cout << "AI dang suy nghi...\n";

                // Goi AI kem lich su hoi thoai
                string answer = engine.chat(
                    prompt,
                    history.getMessages()
                );

                // Hien thi cau tra loi
                cout << "\nAI: " << answer << endl;

                // Luu cau tra loi
                history.addMessage("assistant", answer);

                history.saveHistory("history/chat_history.json");
            }

            break;
        }

        case 4:
        {
            char confirm;

            cout << "Ban co chac chan muon xoa lich su? (Y/N): ";
            cin >> confirm;

            if (confirm == 'Y' || confirm == 'y')
            {
                history.clearHistory();
            }
            else
            {
                cout << "Da huy thao tac xoa!\n";
            }

            break;
        }

        case 0:
        {
            history.saveHistory("history/chat_history.json");

            cout << "Dang thoat chuong trinh...\n";
            break;
        }

        default:
        {
            cout << "Lua chon khong hop le!\n";
            break;
        }
        }

    } while (choice != 0);

    return 0;
}
