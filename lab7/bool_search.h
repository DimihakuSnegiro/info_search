#include "../lab6/index.h"
#include "../lab3-5/stemming.h"
#include "../lab3-5/tokenizer.h"
#include "stack.h"
#include <string>

Vector intersection_set(Vector& vec1, Vector& vec2) {
    int i = 0;
    int j = 0;
    int n = vec1.get_size();
    int m = vec2.get_size();
    Vector result;

    while (i < n and j < m) {
        if (vec1[i] == vec2[j]) {
            result.push_back(vec1[i]);
            i = i + 1;
            j = j + 1;
        }
        else if (vec1[i] > vec2[j]) {
            j = j + 1;
        }
        else {
            i = i + 1;
        }
    }

    return result;
}

Vector union_set(Vector& vec1, Vector& vec2) {
    int i = 0;
    int j = 0;
    int n = vec1.get_size();
    int m = vec2.get_size();
    Vector result;

    while (i < n and j < m) {
        if (vec1[i] == vec2[j]) {
            result.push_back(vec1[i]);
            i = i + 1;
            j = j + 1;
        }
        else if (vec1[i] < vec2[j]) {
            result.push_back(vec1[i]);
            i = i + 1;
        }
        else {
            result.push_back(vec2[j]);
            j = j + 1;
        }
    }

    while (i < n) {
        result.push_back(vec1[i]);
        i = i + 1;
    }

    while (j < m) {
        result.push_back(vec2[j]);
        j = j + 1;
    }

    return result;
}

Vector negative_set(Vector& v, int docs_count) {
    int m = v.get_size();
    int i = 0;
    int j = 0;
    Vector result;

    while (j < m) {
        if (i + 1 == v[j]) {
            i = i + 1;
            j = j + 1;
        }
        else {
            result.push_back(i + 1);
            i = i + 1;
        }
    }

    while (i < docs_count) {
        result.push_back(i + 1);
        i = i + 1;
    }

    return result;
}

bool is_operator(const std::string& token) {
    if (token == "AND") return true;
    if (token == "OR")  return true;
    if (token == "NOT") return true;
    return false;
}

int get_priority(const std::string& op) {
    if (op == "NOT") return 3;
    if (op == "AND") return 2;
    if (op == "OR")  return 1;
    return 0;
}

bool is_space(char c) {
    if (c == ' ')  return true;
    if (c == '\t') return true;
    return false;
}

bool is_separator(char c) {
    if (c == '(') return true;
    if (c == ')') return true;
    return false;
}

void apply_operator(Stack<Vector>& values, const std::string& op, int total_docs) {
    if (op == "NOT") {
        if (!values.is_empty()) {
            Vector val = values.pop();
            Vector result = negative_set(val, total_docs);
            values.push(result);
        }
    }
    else {
        if (values.get_size() >= 2) {

            Vector right = values.pop();
            Vector left = values.pop();

            if (op == "AND") {
                values.push(intersection_set(left, right));
            }
            else if (op == "OR") {
                values.push(union_set(left, right));
            }
        }
    }
}

Vector boolean_search(const std::string& query, Index& index, int total_docs) {
    Stack<Vector> values;
    Stack<std::string> ops;
    std::string current_term;

    Stemmer stemmer;

    for(size_t i = 0; i <= query.length(); i = i + 1) {
        char c;
        if (i < query.length()) {
            c = query[i];
        }
        else {
            c = ' ';
        }

        if (!is_space(c) and !is_separator(c)) {
            current_term = current_term + c;
        }
        else {

            if (!current_term.empty()) {

                if (is_operator(current_term)) {

                    while (!ops.is_empty()) {

                        std::string top_op = ops.top();

                        if (top_op != "(" and get_priority(top_op) >= get_priority(current_term)) {
                            std::string op_to_apply = ops.pop();
                            apply_operator(values, op_to_apply, total_docs);
                        }
                        else {
                            break;
                        }
                    }

                    ops.push(current_term);
                }
                else {
                    to_lower_inplace(current_term);
                    if(index.stemming){
                        stemmer.stem(current_term);
                    }
                    Vector* found = index.search(current_term);

                    if (found != nullptr) {
                        values.push(*found);
                    }
                    else {
                        Vector empty;
                        values.push(empty);
                    }
                }

                current_term.clear();
            }

            if (c == '(') {
                ops.push("(");
            }
            else if (c == ')') {

                while (!ops.is_empty()) {

                    if (ops.top() == "(") {
                        ops.pop();
                        break;
                    }

                    std::string op_to_apply = ops.pop();
                    apply_operator(values, op_to_apply, total_docs);
                }
            }
        }
    }

    while (!ops.is_empty()) {
        std::string op_to_apply = ops.pop();
        apply_operator(values, op_to_apply, total_docs);
    }

    if (values.is_empty()) {
        Vector empty;
        return empty;
    }

    return values.pop();
}