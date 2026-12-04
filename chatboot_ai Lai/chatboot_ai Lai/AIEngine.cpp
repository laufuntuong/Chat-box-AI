
#include "AIEngine.h"
#include <llama.h>
#include <ggml-backend.h>

#include <ctime>
#include <iomanip>
#include <sstream>
#include <iostream>
#include <vector>
#include <string>
#include<cstdio>
#include <algorithm>

using namespace std;
// An log thong tin, chi in loi
static void quietLog(ggml_log_level level, const char* text, void*)
{
    if (level == GGML_LOG_LEVEL_ERROR)
        fputs(text, stderr);
}

// Khoi tao
AIEngine::AIEngine()
{
    model = nullptr;
    context = nullptr;
    currentModel.clear();
    backendLoaded = false;
    llama_log_set(quietLog, nullptr);
    llama_backend_init();

    if (ggml_backend_reg_count() > 0)
    {
        backendLoaded = true;
        cout << "Backend AI da san sang!\n";
    }
    else
    {
        cout << "Khong tim thay backend AI!\n";
    }
}

// Huy
AIEngine::~AIEngine()
{
    unloadModel();
    llama_backend_free();
}

// Nap model GGUF
bool AIEngine::loadModel(string modelPath)
{
    if (!backendLoaded)
    {
        cout << "Backend chua san sang!\n";
        return false;
    }

    cout << "Dang nap model: " << modelPath << endl;

    llama_model_params modelParams =
        llama_model_default_params();

    llama_model* newModel =
        llama_model_load_from_file(
            modelPath.c_str(),
            modelParams
        );

    if (newModel == nullptr)
    {
        cout << "Khong nap duoc model moi!\n";
        return false;
    }

    llama_context_params contextParams =
        llama_context_default_params();

    contextParams.n_ctx = 2048;
    contextParams.n_batch = 512;

    llama_context* newContext =
        llama_init_from_model(
            newModel,
            contextParams
        );

    if (newContext == nullptr)
    {
        llama_model_free(newModel);
        cout << "Khong tao duoc context!\n";
        return false;
    }

    // Chi giai phong model cu sau khi model moi nap thanh cong
    if (context != nullptr)
        llama_free(context);

    if (model != nullptr)
        llama_model_free(model);

    model = newModel;
    context = newContext;
    currentModel = modelPath;

    cout << "Doi model thanh cong!\n";
    return true;
}

// Doi model
bool AIEngine::changeModel(string modelPath)
{
    return loadModel(modelPath);
}

// Kiem tra model
bool AIEngine::isModelLoaded()
{
    return model != nullptr && context != nullptr;
}

// Lay model hien tai
string AIEngine::getCurrentModel()
{
    return currentModel;
}

// Giai phong model
void AIEngine::unloadModel()
{
    if (context != nullptr)
    {
        llama_free(context);
        context = nullptr;
    }

    if (model != nullptr)
    {
        llama_model_free(model);
        model = nullptr;
    }

    currentModel.clear();
}

// Chat voi AI
string AIEngine::chat(
    string prompt,
    const vector<ChatMessage>& history
)
{
    if (!isModelLoaded())
    {
        return "Chua nap model AI!";
    }

    // Lay ngay hien tai tu may tinh
    time_t now = time(nullptr);
    tm localTime{};

    localtime_s(&localTime, &now);

    stringstream dateStream;

    dateStream << "Hom nay la ngay "
        << setfill('0') << setw(2) << localTime.tm_mday
        << "/" << setw(2) << localTime.tm_mon + 1
        << "/" << localTime.tm_year + 1900;

    string today = dateStream.str();

    // Xu ly cau hoi ve ngay hien tai
    if (prompt.find("hom nay") != string::npos ||
        prompt.find("hôm nay") != string::npos ||
        prompt.find("ngay may") != string::npos ||
        prompt.find("ngày mấy") != string::npos)
    {
        return today;
    }

    // Xoa KV cache cu
    llama_memory_clear(llama_get_memory(context), true);

    const llama_vocab* vocab =
        llama_model_get_vocab(model);

    // Xac dinh dinh dang prompt theo ten model
    string modelName = currentModel;

    transform(
        modelName.begin(),
        modelName.end(),
        modelName.begin(),
        ::tolower
    );

    bool isQwen =
        modelName.find("qwen") != string::npos;

    string fullPrompt;

    if (isQwen)
    {
        // Dinh dang ChatML cho Qwen 2.5
        fullPrompt =
            "<|im_start|>system\n"
            "Bạn là một chatbot AI offline thân thiện và hữu ích.\n"
            "Luôn trả lời bằng tiếng Việt có dấu.\n"
            "Trả lời rõ ràng, chính xác và đúng trọng tâm câu hỏi.\n"
            "Ưu tiên giải thích dễ hiểu.\n"
            "Nếu không biết câu trả lời, hãy thành thật nói rằng bạn không biết.\n"
            "<|im_end|>\n";
    }
    else
    {
        // Dinh dang Llama 3.2
        fullPrompt =
            "<|begin_of_text|>"
            "<|start_header_id|>system<|end_header_id|>\n"
            "Bạn là một chatbot AI offline thân thiện và hữu ích.\n"
            "Luôn trả lời bằng tiếng Việt có dấu.\n"
            "Trả lời rõ ràng, chính xác và đúng trọng tâm câu hỏi.\n"
            "Ưu tiên giải thích dễ hiểu.\n"
            "Nếu không biết câu trả lời, hãy thành thật nói rằng bạn không biết.\n"
            "<|eot_id|>";
    }

    // Chi lay 10 tin nhan gan nhat
    size_t start = 0;

    if (history.size() > 10)
    {
        start = history.size() - 10;
    }

    // Them lich su vao prompt
    for (size_t i = start; i < history.size(); i++)
    {
        string role = history[i].role;

        if (role != "user" && role != "assistant")
            continue;

        if (isQwen)
        {
            fullPrompt +=
                "<|im_start|>" + role + "\n";

            fullPrompt += history[i].content;
            fullPrompt += "<|im_end|>\n";
        }
        else
        {
            fullPrompt +=
                "<|start_header_id|>" +
                role +
                "<|end_header_id|>\n";

            fullPrompt += history[i].content;
            fullPrompt += "<|eot_id|>";
        }
    }

    // Them vi tri tra loi cua AI
    if (isQwen)
    {
        fullPrompt += "<|im_start|>assistant\n";
    }
    else
    {
        fullPrompt +=
            "<|start_header_id|>assistant<|end_header_id|>\n";
    }

    // Tokenize prompt
    int nTokens = -llama_tokenize(
        vocab,
        fullPrompt.c_str(),
        (int)fullPrompt.size(),
        nullptr,
        0,
        false,
        true
    );

    if (nTokens <= 0)
    {
        return "Loi tokenize prompt!";
    }

    vector<llama_token> tokens(nTokens);

    int tokenResult = llama_tokenize(
        vocab,
        fullPrompt.c_str(),
        (int)fullPrompt.size(),
        tokens.data(),
        (int)tokens.size(),
        false,
        true
    );

    if (tokenResult < 0)
    {
        return "Khong tokenize duoc prompt!";
    }

    // Cap nhat kich thuoc token thuc te
    tokens.resize(tokenResult);

    // Kiem tra gioi han context
    const int nCtx = 2048;
    const int nBatch = 512;

    if (tokens.empty())
    {
        return "Prompt rong!";
    }

    if ((int)tokens.size() >= nCtx)
    {
        return "Prompt qua dai, vuot gioi han context!";
    }

    // Tao batch
    llama_batch_ext* batch =
        llama_batch_ext_init(context);

    if (batch == nullptr)
    {
        return "Khong tao duoc batch!";
    }

    // Chia prompt thanh cac batch nho
    for (int offset = 0;
        offset < (int)tokens.size();
        offset += nBatch)
    {
        llama_batch_ext_clear(batch);

        int count = min(
            nBatch,
            (int)tokens.size() - offset
        );

        int lastIndex = -1;

        // Them token vao batch
        for (int j = 0; j < count; j++)
        {
            int tokenIndex = offset + j;

            int index = llama_batch_ext_add_token(
                batch,
                0,
                tokens[tokenIndex]
            );

            if (index < 0)
            {
                llama_batch_ext_free(batch);

                return "Loi them token vao batch! Ma loi: "
                    + to_string(index);
            }

            llama_pos pos = tokenIndex;

            llama_batch_ext_set_pos(
                batch,
                index,
                &pos
            );

            lastIndex = index;
        }

        // Chi lay logits o token cuoi cung
        if (offset + count == (int)tokens.size())
        {
            llama_batch_ext_set_output_logits(
                batch,
                lastIndex,
                true
            );
        }

        // Xu ly batch
        int processResult = llama_process(
            context,
            LLAMA_PROCESS_TYPE_DECODE,
            batch
        );

        if (processResult != 0)
        {
            llama_batch_ext_free(batch);

            return "Loi xu ly prompt! Ma loi: "
                + to_string(processResult);
        }
    }

    llama_batch_ext_free(batch);

    // Tao bo lay token
    llama_sampler* sampler =
        llama_sampler_chain_init(
            llama_sampler_chain_default_params()
        );

    if (sampler == nullptr)
    {
        return "Khong tao duoc sampler!";
    }

    llama_sampler_chain_add(
        sampler,
        llama_sampler_init_top_k(40)
    );

    llama_sampler_chain_add(
        sampler,
        llama_sampler_init_top_p(0.9f, 1)
    );

    llama_sampler_chain_add(
        sampler,
        llama_sampler_init_temp(0.2f)
    );

    llama_sampler_chain_add(
        sampler,
        llama_sampler_init_dist(LLAMA_DEFAULT_SEED)
    );

    string answer;

    // Sinh cau tra loi
    for (int i = 0; i < 256; i++)
    {
        llama_token newToken =
            llama_sampler_sample(
                sampler,
                context,
                -1
            );

        // Gap token ket thuc
        if (llama_vocab_is_eog(vocab, newToken))
        {
            break;
        }

        char buffer[1024];

        int length = llama_token_to_piece(
            vocab,
            newToken,
            buffer,
            sizeof(buffer),
            0,
            true
        );

        if (length > 0)
        {
            answer.append(buffer, length);
        }

        // Tao batch moi cho token tiep theo
        llama_batch_ext* nextBatch =
            llama_batch_ext_init(context);

        if (nextBatch == nullptr)
        {
            break;
        }

        int index = llama_batch_ext_add_token(
            nextBatch,
            0,
            newToken
        );

        if (index < 0)
        {
            llama_batch_ext_free(nextBatch);
            break;
        }

        // Vi tri token tiep theo
        llama_pos pos =
            (llama_pos)tokens.size() + i;

        llama_batch_ext_set_pos(
            nextBatch,
            index,
            &pos
        );

        llama_batch_ext_set_output_logits(
            nextBatch,
            index,
            true
        );

        int processResult = llama_process(
            context,
            LLAMA_PROCESS_TYPE_DECODE,
            nextBatch
        );

        llama_batch_ext_free(nextBatch);

        if (processResult != 0)
        {
            break;
        }
    }

    llama_sampler_free(sampler);

    if (answer.empty())
    {
        return "AI khong tao duoc cau tra loi!";
    }

    return answer;
}
