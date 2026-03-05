#include "index.h"
#include <iostream>
#include <string>
#include <filesystem>
#include <fstream>
#include <vector>
#include "../lab3-5/tokenizer.h"
#include "../lab3-5/stemming.h"

Vector::Vector() {
    capacity = 1;
    size = 0;
    docs_id = new int[capacity];
}

Vector::Vector(const Vector& other){
    size = other.size;
    capacity = other.capacity;
    docs_id = new int[capacity];
    for(int i = 0; i < size; ++i){
        docs_id[i] = other.docs_id[i];
    }
}

Vector& Vector::operator = (const Vector& other){
    if(this == &other){
        return *this;
    }
    delete[] docs_id;
    size = other.size;
    capacity = other.capacity;
    docs_id = new int[capacity];
    for(int i = 0; i < size; ++i){
        docs_id[i] = other.docs_id[i];
    }
    return *this;
}

void Vector::resize() {
    capacity *= 2;
    int* new_docs = new int[capacity];
    for (int i = 0; i < size; i++) {
        new_docs[i] = docs_id[i];
        }
    delete[] docs_id;
    docs_id = new_docs;
}

void Vector::push_back(int doc_id) {
    if (size >= capacity){
        resize();
    }
    docs_id[size++] = doc_id;
}

void Vector::clear() {
    delete[] docs_id;
    capacity = 1;
    size = 0;
    docs_id = new int[capacity];
}

int Vector::get_size() const {
    return size;
}

int& Vector::operator [] (int index){
    return docs_id[index];
}

const int& Vector::operator [] (int index) const {
    return docs_id[index];
}

Vector::~Vector() {
    delete[] docs_id;
}

Node::Node(const std::string& w){
    word = w;
    next = nullptr;
}


List::List(){
    head = nullptr;
    tail = nullptr;
}

Node* List::search(const std::string& word){
    Node *cur = head;
    while(cur != nullptr){
        if(cur->word == word){
            return cur;
        }
        cur = cur->next;
    }
    return nullptr;
}

void List::insert(const std::string& word){
    Node *new_node = new Node(word);
    if(head == nullptr){
        head = new_node;
        tail = new_node;
    }
    else{
        tail->next = new_node;
        tail = new_node;
    }
}

void List::add_doc(const std::string& word, int doc_id){
    Node* node = search(word);
    if(node){
        node->docs.push_back(doc_id);
    }
    else{
        insert(word);
        tail->docs.push_back(doc_id);
    }
}

Node* List::get_head(){
    return head;
}

List::~List(){
    Node* cur = head;
    while(cur != nullptr){
        Node* next = cur->next;
        delete cur;
        cur = next;
    }
}


unsigned int Index::hash(const std::string& word) const {
    unsigned long hash_value = 5381;
    for (char c : word) {
        hash_value = (hash_value * 33) + c; 
    }
    return hash_value % TABLE_SIZE;
}

Index::Index(bool stemming) {
    this->stemming = stemming;
    table = new List[TABLE_SIZE];
}

void Index::add(const std::string& word, int doc_id) {
    unsigned int h = hash(word);
    Node* node = table[h].search(word);
        
    if (node != nullptr) {
        if(node->docs.get_size() == 0 or node->docs[node->docs.get_size() - 1] != doc_id){
            node->docs.push_back(doc_id);
        }    
    } 
    else {
        table[h].add_doc(word, doc_id);
    }
}

Vector* Index::search(const std::string& word) {
    unsigned int h = hash(word);
    Node* node = table[h].search(word);
        
    if (node != nullptr) {
        return &(node->docs);
    } 
    else {
        return nullptr;
    }
}

void Index::build_index(const std::string& path) {
    int doc_id = 1;
    for (int i = 1; i <= 30000; ++i) {
        Tokenizer tokenizer;
        Stemmer stemmer;
        tokenizer.process_file(path + std::to_string(i) + ".txt");
        std::vector<std::string> tokens = tokenizer.get_tokens();
        for (auto& token : tokens) {
            if (stemming) {
                stemmer.stem(token);
            }
            add(token, doc_id);
        }
        doc_id++;
    }
}

void Index::save_to_binary(const std::string& output_file) {
    std::ofstream out(output_file, std::ios::binary);

    for(int i = 0; i < TABLE_SIZE; ++i) {
        Node* cur = table[i].get_head();
        while(cur != nullptr) {
            int word_len = cur->word.size();
            out.write(reinterpret_cast<const char*>(&word_len), sizeof(word_len));
            out.write(cur->word.c_str(), word_len);
            int doc_count = cur->docs.get_size();
            out.write(reinterpret_cast<const char*>(&doc_count), sizeof(doc_count));
            for(int j = 0; j < doc_count; ++j) {
                int doc_id = cur->docs[j];
                out.write(reinterpret_cast<const char*>(&doc_id), sizeof(doc_id));
            }

            cur = cur->next;
        }
    }

    out.close();
}

void Index::load_from_binary(const std::string& input_file) {
    std::ifstream in(input_file, std::ios::binary);

    while(in.peek() != EOF) {
        int word_len;
        in.read(reinterpret_cast<char*>(&word_len), sizeof(word_len));

        std::string word(word_len, ' ');
        in.read(&word[0], word_len);
        int doc_count;
        in.read(reinterpret_cast<char*>(&doc_count), sizeof(doc_count));

        for(int i = 0; i < doc_count; ++i) {
            int doc_id;
            in.read(reinterpret_cast<char*>(&doc_id), sizeof(doc_id));
            add(word, doc_id);
        }
    }

    in.close();
}

Index::~Index() {
    delete[] table;
}