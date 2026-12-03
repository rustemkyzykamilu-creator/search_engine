#include "search_server.h"

#include <algorithm>
#include <map>
#include <set>
#include <sstream>

namespace
{
std::set<std::string> SplitIntoUniqueWords(const std::string &query)
{
    std::set<std::string> words;
    std::istringstream stream(query);
    std::string word;
    while (stream >> word)
    {
        words.insert(word);
    }
    return words;
}
}

std::vector<std::vector<RelativeIndex>> SearchServer::search(
    const std::vector<std::string> &queries_input,
    size_t max_responses)
{
    std::vector<std::vector<RelativeIndex>> results;
    results.reserve(queries_input.size());

    for (const auto &query : queries_input)
    {
        std::map<size_t, size_t> absolute_relevance;
        for (const auto &word : SplitIntoUniqueWords(query))
        {
            for (const auto &entry : _index.GetWordCount(word))
            {
                absolute_relevance[entry.doc_id] += entry.count;
            }
        }

        std::vector<RelativeIndex> found_docs;
        if (!absolute_relevance.empty())
        {
            size_t max_relevance = 0;
            for (const auto &[doc_id, relevance] : absolute_relevance)
            {
                max_relevance = std::max(max_relevance, relevance);
            }
            found_docs.reserve(absolute_relevance.size());
            for (const auto &[doc_id, relevance] : absolute_relevance)
            {
                found_docs.push_back({doc_id, static_cast<float>(relevance) / static_cast<float>(max_relevance)});
            }
            std::sort(found_docs.begin(), found_docs.end(),
                      [](const RelativeIndex &left, const RelativeIndex &right) {
                          if (left.rank != right.rank)
                          {
                              return left.rank > right.rank;
                          }
                          return left.doc_id < right.doc_id;
                      });
            if (found_docs.size() > max_responses)
            {
                found_docs.resize(max_responses);
            }
        }
        results.push_back(std::move(found_docs));
    }
    return results;
}
