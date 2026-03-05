#ifndef STACK_H
#define STACK_H

template <typename T>
class Stack {
private:
    struct StackNode {
        T data;
        StackNode* next;
        StackNode(const T& val, StackNode* n = nullptr) : data(val), next(n) {}
    };

    StackNode* topNode;
    int current_size;

public:
    Stack() : topNode(nullptr), current_size(0) {}

    ~Stack() {
        while (topNode) {
            pop();
        }
    }

    void push(const T& val) {
        topNode = new StackNode(val, topNode);
        current_size++;
    }

    T pop() {
        StackNode* temp = topNode;
        T val = temp->data;
        topNode = topNode->next;
        delete temp;
        current_size--;
        return val;
    }

    T top() const {
        return topNode->data;
    }

    int get_size() const {
        return current_size;
    }

    bool is_empty(){
        return current_size == 0;
    }
};

#endif