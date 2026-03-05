#ifndef TOKENIZER_H
#define TOKENIZER_H

#include <string>
#include <unordered_map>
#include <vector>

void to_lower_inplace(std::string& s);
int utf8_length(const std::string& s);

class Tokenizer {
private:
    std::unordered_map<std::string, int> tokens;
    int total_token_length = 0;
    int processed_bytes = 0;
    int total_tokens_count = 0;
    int total_characters_count = 0;
    
    bool is_cyrillic_start(unsigned char c1, unsigned char c2);
    bool is_latin(unsigned char c);
    bool is_stop_word(const std::string& token);

public:
    void process_file(const std::string& path); 
    void process_corpus(const std::string& folder);
    std::vector<std::string> get_tokens();
};

#endif