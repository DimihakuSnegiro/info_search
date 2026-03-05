#include "tokenizer.h"
#include <iostream>
#include <fstream>
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <unordered_set>

static const std::unordered_set<std::string> STOP_WORDS = {
    "в","и","на","с","что","для","не","по","года","как",
    "а","к","из","от","за","будет","до","это","но",
    "о","также","ещё","при","более","уже","или","может",
    "его","у","этом","то","только","их","которые","он","же",
    "после","так","со","можно","который","если","чем",
    "её","чтобы","однако","под","они","этого","без","во","том",
    "того","все","которая","будут","пока","она","лет","этот",
    "всё","через","этой","когда","мы","несколько","был","была",
    "были","тем","хотя","между","где","быть","поскольку",
    "один","например","других","лишь","год","раз","всех","бы",
    "сейчас","случае","таких","поэтому","своих","над","менее",
    "почти","именно","которых","три","такие","них","нет","имеет",
    "примерно","кроме","эта","ли","своей","стороны","просто",
    "очень","свои","свою","нового","такой","некоторые","часть",
    "первый","этих","которой","несмотря", "себя","одной",
    "особенно","образом","числе","либо","тогда","таким"
};

int utf8_length(const std::string& s){
    int count = 0;
    for(unsigned char c : s){
        if((c & 0xC0) != 0x80) count++;
    }
    return count;
}

void to_lower_inplace(std::string& s){
    for(size_t i = 0; i < s.size(); ++i){
        unsigned char c = static_cast<unsigned char>(s[i]);

        if(c >= 'A' and c <= 'Z'){
            s[i] = static_cast<char>(c + 32);
        }
        else if(c == 0xD0 and i + 1 < s.size()){
            unsigned char next = static_cast<unsigned char>(s[i + 1]);

            if(next >= 0x90 and next <= 0x9F){
                s[i + 1] = static_cast<char>(next + 0x20);
            }
            else if(next >= 0xA0 and next <= 0xAF){
                s[i] = static_cast<char>(0xD1);
                s[i + 1] = static_cast<char>(next - 0x20);
            }
            else if(next == 0x81){
                s[i] = static_cast<char>(0xD1);
                s[i + 1] = static_cast<char>(0x91);
            }

            i++;
        }
        else if(c == 0xD1 and i + 1 < s.size()){
            i++;
        }
    }
}

bool Tokenizer::is_cyrillic_start(unsigned char c1, unsigned char c2){
    if(c1 == 0xD0) return (c2 >= 0x80 and c2 <= 0xBF);
    if(c1 == 0xD1) return (c2 >= 0x80 and c2 <= 0xBF);
    return false;
}

bool Tokenizer::is_latin(unsigned char c){
    return (c >= 'A' and c <= 'Z') or (c >= 'a' and c <= 'z');
}

bool Tokenizer::is_stop_word(const std::string& token){
    return STOP_WORDS.find(token) != STOP_WORDS.end();
}

void Tokenizer::process_file(const std::string& path){
    std::ifstream in(path, std::ios::binary);

    std::string buffer(
        (std::istreambuf_iterator<char>(in)),
        std::istreambuf_iterator<char>()
    );

    processed_bytes += buffer.size();
    
    std::string current_token;

    // Используем size_t вместо int
    for(size_t i = 0; i < buffer.size(); ++i){
        unsigned char uc = static_cast<unsigned char>(buffer[i]);

        bool is_letter = false;
        int bytes_to_consume = 1;

        if(is_latin(uc)){
            is_letter = true;
        }
        else if((uc == 0xD0 or uc == 0xD1) and i + 1 < buffer.size()){
            if(is_cyrillic_start(uc, static_cast<unsigned char>(buffer[i + 1]))){
                is_letter = true;
                bytes_to_consume = 2;
            }
        }

        if(is_letter){
            current_token += buffer[i];

            if(bytes_to_consume == 2){
                current_token += buffer[++i];
            }
        }
        else{
            if(!current_token.empty()){
                to_lower_inplace(current_token);

                if(!is_stop_word(current_token)){
                    tokens[current_token]++;
                    total_tokens_count++;
                    total_characters_count += utf8_length(current_token);
                }

                current_token.clear();
            }
        }
    }
    if(!current_token.empty()){
        to_lower_inplace(current_token);

        if(!is_stop_word(current_token)){
            tokens[current_token]++;
            total_tokens_count++;
            total_characters_count += utf8_length(current_token);
        }
    }
}

std::vector<std::string> Tokenizer::get_tokens(){
    std::vector<std::string> result;
    result.reserve(tokens.size());

    for(auto const& [token, count] : tokens){
        result.push_back(token);
    }

    return result;
}

void Tokenizer::process_corpus(const std::string& path){
    auto start = std::chrono::high_resolution_clock::now();

    processed_bytes = 0;
    total_tokens_count = 0;
    total_characters_count = 0;

    std::string folder = path;

    if(!folder.empty() and folder.back() != '/' and folder.back() != '\\'){
        folder += "/";
    }

    // Используем int для счетчика файлов (так как файлов 30000, это безопасно)
    for(int i = 1; i <= 30000; ++i){
        process_file(folder + std::to_string(i) + ".txt");
    }

    double avg_token_length = 0.0;

    if(total_tokens_count > 0){
        avg_token_length =
        static_cast<double>(total_characters_count) /
        total_tokens_count;
    }

    auto end = std::chrono::high_resolution_clock::now();
    double elapsed =
        std::chrono::duration<double>(end - start).count();

    std::cout << "Unique tokens (without stop words): " << tokens.size() << std::endl;

    std::cout << "Total tokens (without stop words):  " << total_tokens_count << std::endl;

    std::cout << "Average token length: " << std::fixed << std::setprecision(2) << avg_token_length << " characters" << std::endl;

    std::cout << "Total characters in tokens: " << total_characters_count << std::endl;

    std::cout << "Execution time: " << std::fixed << std::setprecision(3) << elapsed << " s" << std::endl;

    if(elapsed > 0){
        std::cout << "Processing speed: " << (processed_bytes / 1024.0 / 1024.0 / elapsed) << " MB/s\n";
    }

    std::vector<std::pair<std::string, int>> sorted(
        tokens.begin(), tokens.end()
    );

    std::sort(
        sorted.begin(),
        sorted.end(),
        [](const auto& a, const auto& b){
            if(a.second != b.second)
                return a.second > b.second;
            return a.first < b.first;
        }
    );

    std::ofstream out("tokens_frequency.csv");

    out << "token,count\n";

    for(const auto& p : sorted){
        out << "\"" << p.first << "\"," << p.second << "\n";
    }
}