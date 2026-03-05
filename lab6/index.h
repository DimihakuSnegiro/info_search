#ifndef INDEX_H
#define INDEX_H

#include <string>
#include <vector>

class Vector {
private:
    int* docs_id;
    int capacity;
    int size;
    void resize();
public:
    Vector();
    Vector(const Vector& other);
    Vector& operator = (const Vector& other);
    ~Vector();
    void push_back(int doc_id);
    void clear();
    int get_size() const;
    int& operator[](int index);
    const int& operator[](int index) const;
};

struct Node {
    std::string word;
    Vector docs;
    Node* next;
    Node(const std::string& w);
};

class List {
private:
    Node* head;
    Node* tail;
public:
    List();
    ~List();
    Node* search(const std::string& word);
    void insert(const std::string& word);
    void add_doc(const std::string& word, int doc_id);
    Node* get_head();
};

class Index {
private:
    static const int TABLE_SIZE = 10007;
    List* table;
    unsigned int hash(const std::string& word) const;
public:
    bool stemming;
    Index(bool stemming);
    ~Index();
    void add(const std::string& word, int doc_id);
    Vector* search(const std::string& word);
    void build_index(const std::string& path);
    void save_to_binary(const std::string& output_file);
    void load_from_binary(const std::string& input_file);
};

#endif