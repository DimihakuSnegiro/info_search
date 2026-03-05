#ifndef STEMMER_H
#define STEMMER_H

#include <string>
#include <vector>

class Stemmer {
public:
    void stem(std::string& word);
private:
    bool remove_suffix(std::string& rv_part, const std::vector<std::string>& suffixes);
    int find_rv(const std::string& word);
    bool is_vowel_utf8(const std::string& s);
    std::vector<std::string> utf8_split(const std::string& word);
};

#endif