#include <string>
#include <vector>

#include "gtest/gtest.h"
#include "inverted_index.h"
#include "search_server.h"

using namespace std;

TEST(TestCaseSearchServer, TestSimple)
{
    const vector<string> docs = {
        "milk milk milk milk water water water",
        "milk water water",
        "milk milk milk milk milk water water water water water",
        "americano cappuccino"};
    const vector<string> request = {"milk water", "sugar"};
    const std::vector<vector<RelativeIndex>> expected = {
        {{2, 1},
         {0, 0.7},
         {1, 0.3}},
        {}};
    InvertedIndex idx;
    idx.UpdateDocumentBase(docs);
    SearchServer srv(idx);
    std::vector<vector<RelativeIndex>> result = srv.search(request);
    ASSERT_EQ(result, expected);
}

TEST(TestCaseSearchServer, TestTop5)
{
    const vector<string> docs = {
        "london is the capital of great britain",
        "paris is the capital of france",
        "berlin is the capital of germany",
        "rome is the capital of italy",
        "madrid is the capital of spain",
        "lisboa is the capital of portugal",
        "bern is the capital of switzerland",
        "moscow is the capital of russia",
        "kiev is the capital of ukraine",
        "minsk is the capital of belarus",
        "astana is the capital of kazakhstan",
        "beijing is the capital of china",
        "tokyo is the capital of japan",
        "bangkok is the capital of thailand",
        "welcome to moscow the capital of russia the third rome",
        "amsterdam is the capital of netherlands",
        "helsinki is the capital of finland",
        "oslo is the capital of norway",
        "stockholm is the capital of sweden",
        "riga is the capital of latvia",
        "tallinn is the capital of estonia",
        "warsaw is the capital of poland"};
    const vector<string> request = {"moscow is the capital of russia"};
    const std::vector<vector<RelativeIndex>> expected = {
        {{7, 1},
         {14, 1},
         {0, 0.666666687},
         {1, 0.666666687},
         {2, 0.666666687}}};
    InvertedIndex idx;
    idx.UpdateDocumentBase(docs);
    SearchServer srv(idx);
    std::vector<vector<RelativeIndex>> result = srv.search(request);
    ASSERT_EQ(result, expected);
}

TEST(TestCaseSearchServer, TestResponsesLimit)
{
    InvertedIndex idx;
    idx.UpdateDocumentBase({"cat", "cat cat", "cat cat cat"});
    SearchServer srv(idx);
    std::vector<vector<RelativeIndex>> result = srv.search({"cat"}, 2);
    ASSERT_EQ(result.size(), 1u);
    ASSERT_EQ(result[0].size(), 2u);
    ASSERT_EQ(result[0][0].doc_id, 2u);
    ASSERT_EQ(result[0][1].doc_id, 1u);
}

TEST(TestCaseSearchServer, TestEmptyRequest)
{
    InvertedIndex idx;
    idx.UpdateDocumentBase({"cat"});
    SearchServer srv(idx);
    std::vector<vector<RelativeIndex>> result = srv.search({""});
    ASSERT_EQ(result.size(), 1u);
    ASSERT_TRUE(result[0].empty());
}

TEST(TestCaseSearchServer, TestRepeatedWordsInRequest)
{
    InvertedIndex idx;
    idx.UpdateDocumentBase({"cat dog", "cat cat"});
    SearchServer srv(idx);
    std::vector<vector<RelativeIndex>> result = srv.search({"cat cat cat"});
    const std::vector<vector<RelativeIndex>> expected = {{{1, 1}, {0, 0.5}}};
    ASSERT_EQ(result, expected);
}
