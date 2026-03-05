#include "stemming.h"
#include <algorithm>

static const std::vector<std::string> vowels = { "а","е","ё","и","о","у","ы","э","ю","я" };
static const std::vector<std::string> reflexive = { "ся","сь" };
static const std::vector<std::string> participle = { "ивш","ывш","ующ","ем","нн","вш","ющ","щ" };
static const std::vector<std::string> adjective = {
    "ыми","ими","его","ого","ему","ому","ее","ие","ые","ое",
    "ей","ий","ый","ой","ем","им","ым","ом","их","ых",
    "ую","юю","ая","яя","ою","ею"
};
static const std::vector<std::string> verb = {
    "ивать","ывать","аешь","ает","яет","ует","ать","ять","еть",
    "али","яли","ели","ите","или","ыли","ейте","уйте",
    "ило","ыло","ено","уют","ешь","ишь","ите","ила",
    "ыла","ена","ят","ит","ыт","ет","ат","ют","ил",
    "ыл","им","ым","ен","ую","ю","л"
};
static const std::vector<std::string> noun = {
    "иями","ями","ами","ией","ию","ия","ья","ов","ев",
    "ие","ье","ах","ях","ы","ь","и","у","я","о","е","а"
};

std::vector<std::string> Stemmer::utf8_split(const std::string& word) {
    std::vector<std::string> result;
    for (size_t i = 0; i < word.size(); ++i) {
        unsigned char c = word[i];
        int len = 1;
        if ((c & 0x80) == 0) len = 1;
        else if ((c & 0xE0) == 0xC0) len = 2;
        else if ((c & 0xF0) == 0xE0) len = 3;
        else if ((c & 0xF8) == 0xF0) len = 4;
        result.push_back(word.substr(i, len));
        i += len - 1;
    }
    return result;
}

bool Stemmer::is_vowel_utf8(const std::string& s) {
    return std::find(vowels.begin(), vowels.end(), s) != vowels.end();
}

int Stemmer::find_rv(const std::string& word) {
    auto letters = utf8_split(word);
    for (size_t i = 0; i < letters.size(); ++i) {
        if (is_vowel_utf8(letters[i])) {
            int pos = 0;
            for (size_t j = 0; j <= i; ++j){
                pos += letters[j].size();
            }
            return pos;
        }
    }
    return word.size();
}

bool Stemmer::remove_suffix(std::string& rv_part, const std::vector<std::string>& suffixes) {
    std::string best_match;
    for (const auto& s : suffixes) {
        if (rv_part.size() >= s.size() and rv_part.compare(rv_part.size() - s.size(), s.size(), s) == 0) {
            if (s.size() > best_match.size()) best_match = s;
        }
    }
    if (!best_match.empty()) {
        rv_part.erase(rv_part.size() - best_match.size());
        return true;
    }
    return false;
}

void Stemmer::stem(std::string& word) {
    if (word.size() < 4) return;

    int rv_pos = find_rv(word);
    if (rv_pos >= (int)word.size()) return;

    std::string stem_part = word.substr(0, rv_pos);
    std::string rv_part = word.substr(rv_pos);

    remove_suffix(rv_part, reflexive);

    bool step2_done = false;
    
    if (remove_suffix(rv_part, adjective)) {
        remove_suffix(rv_part, participle);
        step2_done = true;
    }
    
    if (!step2_done) {
        if (!remove_suffix(rv_part, verb)) {
            remove_suffix(rv_part, noun);
        }
    }

    auto letters = utf8_split(rv_part);
    if (!letters.empty() and letters.back() == "и") {
        letters.pop_back();
    }

    if (letters.size() >= 2 and letters[letters.size()-2] == "н" and letters.back() == "н") {
        letters.pop_back(); 
    }

    if (!letters.empty() and letters.back() == "ь") {
        letters.pop_back();
    }

    rv_part.clear();
    for (const auto& l : letters) rv_part += l;
    word = stem_part + rv_part;
}