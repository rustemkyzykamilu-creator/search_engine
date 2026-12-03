#include "inverted_index.h"

#include <sstream>
#include <thread>
#include <utility>

namespace
{
std::map<std::string, size_t> CountWords(const std::string &text)
{
    std::map<std::string, size_t> word_counts;
    std::istringstream stream(text);
    std::string word;
    while (stream >> word)
    {
        ++word_counts[word];
    }
    return word_counts;
}
}

void InvertedIndex::UpdateDocumentBase(std::vector<std::string> input_docs)
{
    docs = std::move(input_docs);
    freq_dictionary.clear();

    std::vector<std::map<std::string, size_t>> doc_word_counts(docs.size());
    std::vector<std::thread> workers;
    workers.reserve(docs.size());

    for (size_t doc_id = 0; doc_id < docs.size(); ++doc_id)
    {
        workers.emplace_back([this, &doc_word_counts, doc_id]() {
            doc_word_counts[doc_id] = CountWords(docs[doc_id]);
        });
    }
    for (auto &worker : workers)
    {
        worker.join();
    }

    for (size_t doc_id = 0; doc_id < doc_word_counts.size(); ++doc_id)
    {
        for (const auto &[word, count] : doc_word_counts[doc_id])
        {
            freq_dictionary[word].push_back({doc_id, count});
        }
    }
}

std::vector<Entry> InvertedIndex::GetWordCount(const std::string &word) const
{
    auto found = freq_dictionary.find(word);
    if (found == freq_dictionary.end())
    {
        return {};
    }
    return found->second;
}
