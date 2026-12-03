#include "converter_json.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

namespace
{
const char *config_path = "config.json";
const char *requests_path = "requests.json";
const char *answers_path = "answers.json";

nlohmann::json ReadConfig()
{
    std::ifstream file(config_path);
    if (!file.is_open())
    {
        throw std::runtime_error("config file is missing");
    }
    nlohmann::json config = nlohmann::json::parse(file);
    if (!config.is_object() || !config.contains("config") || !config["config"].is_object() || config["config"].empty())
    {
        throw std::runtime_error("config file is empty");
    }
    const auto &settings = config["config"];
    if (!settings.contains("version") || settings["version"] != engine_version)
    {
        throw std::runtime_error("config.json has incorrect file version");
    }
    return config;
}

std::string ReadTextFile(const std::string &path)
{
    std::ifstream file(path);
    std::ostringstream content;
    content << file.rdbuf();
    return content.str();
}

std::string MakeRequestId(size_t number)
{
    std::ostringstream id;
    id << "request" << std::setw(3) << std::setfill('0') << number;
    return id.str();
}
}

std::string ConverterJSON::GetEngineName()
{
    return ReadConfig()["config"].value("name", std::string());
}

std::vector<std::string> ConverterJSON::GetTextDocuments()
{
    nlohmann::json config = ReadConfig();
    std::vector<std::string> documents;
    if (!config.contains("files"))
    {
        return documents;
    }
    for (const auto &path : config["files"])
    {
        std::string file_path = path.get<std::string>();
        if (!std::ifstream(file_path).is_open())
        {
            std::cerr << "file " << file_path << " not found" << std::endl;
            documents.push_back({});
            continue;
        }
        documents.push_back(ReadTextFile(file_path));
    }
    return documents;
}

int ConverterJSON::GetResponsesLimit()
{
    nlohmann::json config = ReadConfig();
    int limit = config["config"].value("max_responses", default_responses_limit);
    return limit > 0 ? limit : default_responses_limit;
}

std::vector<std::string> ConverterJSON::GetRequests()
{
    std::ifstream file(requests_path);
    if (!file.is_open())
    {
        throw std::runtime_error("requests file is missing");
    }
    nlohmann::json requests = nlohmann::json::parse(file);
    std::vector<std::string> result;
    if (!requests.contains("requests"))
    {
        return result;
    }
    for (const auto &request : requests["requests"])
    {
        result.push_back(request.get<std::string>());
    }
    return result;
}

void ConverterJSON::putAnswers(std::vector<std::vector<std::pair<int, float>>> answers)
{
    nlohmann::ordered_json output;
    output["answers"] = nlohmann::ordered_json::object();

    for (size_t index = 0; index < answers.size(); ++index)
    {
        nlohmann::ordered_json answer;
        if (answers[index].empty())
        {
            answer["result"] = "false";
        }
        else
        {
            answer["result"] = "true";
            answer["relevance"] = nlohmann::ordered_json::array();
            for (const auto &[doc_id, rank] : answers[index])
            {
                nlohmann::ordered_json item;
                item["docid"] = doc_id;
                item["rank"] = std::round(static_cast<double>(rank) * 1000.0) / 1000.0;
                answer["relevance"].push_back(item);
            }
        }
        output["answers"][MakeRequestId(index + 1)] = answer;
    }

    std::ofstream file(answers_path, std::ios::trunc);
    file << output.dump(4) << std::endl;
}
