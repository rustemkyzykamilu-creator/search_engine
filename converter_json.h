#pragma once

#include <string>
#include <utility>
#include <vector>

inline constexpr const char *engine_version = "0.1";
inline constexpr int default_responses_limit = 5;

class ConverterJSON
{
public:
    ConverterJSON() = default;

    std::vector<std::string> GetTextDocuments();

    int GetResponsesLimit();

    std::vector<std::string> GetRequests();

    void putAnswers(std::vector<std::vector<std::pair<int, float>>> answers);

    std::string GetEngineName();
};
