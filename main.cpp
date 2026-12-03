#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "converter_json.h"
#include "inverted_index.h"
#include "search_server.h"

int main()
{
    try
    {
        ConverterJSON converter;
        const std::string engine_name = converter.GetEngineName();
        std::cout << "Starting " << engine_name << std::endl;

        InvertedIndex index;
        index.UpdateDocumentBase(converter.GetTextDocuments());

        SearchServer server(index);
        auto found = server.search(converter.GetRequests(), static_cast<size_t>(converter.GetResponsesLimit()));

        std::vector<std::vector<std::pair<int, float>>> answers;
        answers.reserve(found.size());
        for (const auto &request_result : found)
        {
            std::vector<std::pair<int, float>> answer;
            answer.reserve(request_result.size());
            for (const auto &relative_index : request_result)
            {
                answer.emplace_back(static_cast<int>(relative_index.doc_id), relative_index.rank);
            }
            answers.push_back(std::move(answer));
        }
        converter.putAnswers(std::move(answers));
        std::cout << "Search completed, results saved to answers.json" << std::endl;
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << std::endl;
        return 1;
    }
    return 0;
}
