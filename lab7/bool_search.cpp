#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>
#include "../lab6/index.h"
#include "bool_search.h"
#include <cstdlib>

struct Document {
    std::string title;
    std::string url;
};

int main(int argc, char* argv[]) {
    if (argc != 5) {
        std::cerr << " <docs_path> <index_path> <max_count_docs> <use_stemming>\n";
        return 1;
    }

    std::string docs_path = argv[1];
    std::string index_path = argv[2];
    int max_count_docs = std::atoi(argv[3]);
    bool use_stemming = std::atoi(argv[4]) != 0;

    std::string query;
    std::getline(std::cin, query);

    std::ifstream in(docs_path, std::ios::binary);

    int docs_count = 0;
    in.read(reinterpret_cast<char*>(&docs_count), sizeof(docs_count));

    Document* documents = new Document[docs_count];

    for (int i = 0; i < docs_count; ++i) {
        int title_len = 0;
        in.read(reinterpret_cast<char*>(&title_len), sizeof(title_len));
        documents[i].title.resize(title_len);
        in.read(&documents[i].title[0], title_len);

        int url_len = 0;
        in.read(reinterpret_cast<char*>(&url_len), sizeof(url_len));
        documents[i].url.resize(url_len);
        in.read(&documents[i].url[0], url_len);
    }

    in.close();

    Index index(use_stemming);
    index.load_from_binary(index_path);

    Vector result = boolean_search(query, index, docs_count);

    if (result.get_size() == 0) {
        std::cout << "Not found\n";
    } 
    else {
        std::cout << "Всего найдено: " << result.get_size() << "\n";
        for (int i = 0; i < result.get_size(); ++i) {
            int doc_id = result[i] - 1;
            if (i >= max_count_docs){
                break;
            }
            if (doc_id >= 0 and doc_id < docs_count){
                std::cout << doc_id << " " << documents[doc_id].title << " " << documents[doc_id].url << std::endl;
            }
        }
    }

    delete[] documents;
    return 0;
}