#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

#include "converter_json.h"
#include "gtest/gtest.h"

namespace fs = std::filesystem;

class ConverterJsonTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        original_dir = fs::current_path();
        work_dir = fs::temp_directory_path() / "search_engine_converter_test";
        fs::remove_all(work_dir);
        fs::create_directories(work_dir);
        fs::current_path(work_dir);
    }

    void TearDown() override
    {
        fs::current_path(original_dir);
        fs::remove_all(work_dir);
    }

    void WriteFile(const std::string &name, const std::string &content)
    {
        std::ofstream file(name);
        file << content;
    }

    fs::path original_dir;
    fs::path work_dir;
};

TEST_F(ConverterJsonTest, MissingConfigThrows)
{
    ConverterJSON converter;
    try
    {
        converter.GetResponsesLimit();
        FAIL();
    }
    catch (const std::runtime_error &error)
    {
        ASSERT_STREQ(error.what(), "config file is missing");
    }
}

TEST_F(ConverterJsonTest, EmptyConfigThrows)
{
    WriteFile("config.json", "{}");
    ConverterJSON converter;
    try
    {
        converter.GetEngineName();
        FAIL();
    }
    catch (const std::runtime_error &error)
    {
        ASSERT_STREQ(error.what(), "config file is empty");
    }
}

TEST_F(ConverterJsonTest, WrongVersionThrows)
{
    WriteFile("config.json", R"({"config": {"name": "Engine", "version": "9.9"}})");
    ConverterJSON converter;
    try
    {
        converter.GetEngineName();
        FAIL();
    }
    catch (const std::runtime_error &error)
    {
        ASSERT_STREQ(error.what(), "config.json has incorrect file version");
    }
}

TEST_F(ConverterJsonTest, DefaultResponsesLimitIsFive)
{
    WriteFile("config.json", R"({"config": {"name": "Engine", "version": "0.1"}})");
    ConverterJSON converter;
    ASSERT_EQ(converter.GetResponsesLimit(), 5);
    ASSERT_EQ(converter.GetEngineName(), "Engine");
}

TEST_F(ConverterJsonTest, ReadsDocumentsAndKeepsIdsForMissingFiles)
{
    WriteFile("a.txt", "first document");
    WriteFile("c.txt", "third document");
    WriteFile("config.json",
              R"({"config": {"name": "Engine", "version": "0.1", "max_responses": 3},
                  "files": ["a.txt", "missing.txt", "c.txt"]})");
    ConverterJSON converter;
    std::vector<std::string> documents = converter.GetTextDocuments();
    ASSERT_EQ(documents.size(), 3u);
    ASSERT_EQ(documents[0], "first document");
    ASSERT_EQ(documents[1], "");
    ASSERT_EQ(documents[2], "third document");
    ASSERT_EQ(converter.GetResponsesLimit(), 3);
}

TEST_F(ConverterJsonTest, ReadsRequests)
{
    WriteFile("requests.json", R"({"requests": ["milk water", "sugar"]})");
    ConverterJSON converter;
    std::vector<std::string> requests = converter.GetRequests();
    ASSERT_EQ(requests.size(), 2u);
    ASSERT_EQ(requests[0], "milk water");
    ASSERT_EQ(requests[1], "sugar");
}

TEST_F(ConverterJsonTest, WritesAnswersInExpectedFormat)
{
    ConverterJSON converter;
    converter.putAnswers({{{0, 1.0f}, {1, 0.7f}}, {}});
    std::ifstream file("answers.json");
    ASSERT_TRUE(file.is_open());
    nlohmann::json answers = nlohmann::json::parse(file);

    ASSERT_EQ(answers["answers"]["request001"]["result"], "true");
    ASSERT_EQ(answers["answers"]["request001"]["relevance"].size(), 2u);
    ASSERT_EQ(answers["answers"]["request001"]["relevance"][0]["docid"], 0);
    ASSERT_DOUBLE_EQ(answers["answers"]["request001"]["relevance"][0]["rank"].get<double>(), 1.0);
    ASSERT_EQ(answers["answers"]["request001"]["relevance"][1]["docid"], 1);
    ASSERT_DOUBLE_EQ(answers["answers"]["request001"]["relevance"][1]["rank"].get<double>(), 0.7);
    ASSERT_EQ(answers["answers"]["request002"]["result"], "false");
    ASSERT_FALSE(answers["answers"]["request002"].contains("relevance"));
}

TEST_F(ConverterJsonTest, AnswersFileIsOverwritten)
{
    WriteFile("answers.json", "old content that must disappear");
    ConverterJSON converter;
    converter.putAnswers({{}});
    std::ifstream file("answers.json");
    nlohmann::json answers = nlohmann::json::parse(file);
    ASSERT_EQ(answers["answers"]["request001"]["result"], "false");
}
