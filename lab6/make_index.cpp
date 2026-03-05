#include "index.h"
#include <iostream>
#include <string>

int main() {
    std::string text_path;
    std::string index_path;
    std::cin >> text_path;
    std::cin >> index_path;
    bool use_stemming = true;
    Index index_stemming(use_stemming);
    index_stemming.build_index(text_path);
    use_stemming = false;
    Index index(use_stemming);
    index.build_index(text_path);
    index.save_to_binary(index_path + "index.bin");
    index_stemming.save_to_binary(index_path + "index_stem.bin");
    return 0;
}