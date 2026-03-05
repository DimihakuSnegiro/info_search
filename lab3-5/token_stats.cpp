#include <iostream>
#include "tokenizer.h"

int main() {
    Tokenizer tokenizer;
    std::string path;
    std::cin >> path;
    tokenizer.process_corpus(path);
    return 0;
}