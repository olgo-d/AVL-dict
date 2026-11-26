#pragma once 

#include <string>
#include <cstdint>
#include <fstream>

namespace dictionary {

struct Node {
    std::string key;
    std::uint64_t data;

    std::uint64_t height;
    struct Node* left;
    struct Node* right;
};


class AVL_dictionary{
private:
    Node* root_;

    Node* init(const std::string& key, std::uint64_t data);
    Node* search(Node* node, const std::string& key) const;

    std::uint64_t getHeight(const Node* node) const;
    int getBalance(const Node* node) const;
    void updateHeight(Node* node);

    Node* rotateLeft(Node* node);
    Node* rotateRight(Node* node);

    Node* balance(Node* node);

    Node* insert(
        Node* node,
        const std::string& key,
        std::uint64_t data,
        bool& inserted
    );

    Node* remove(
        Node* node,
        const std::string& key,
        bool& removed
    );

    Node* findMin(Node* node) const;
    Node* removeMin(Node* node);

    void clear(Node* node);
    std::uint64_t countNodes(const Node* node) const;
    void treeSave(const Node* node, std::ofstream& filename) const;

public:
    AVL_dictionary();
    ~AVL_dictionary();

    Node* root() const;

    AVL_dictionary(const AVL_dictionary&) = delete;
    AVL_dictionary& operator=(const AVL_dictionary&) = delete;

    void searchNode(const std::string& key);
    void addNode(const std::string& key, std::uint64_t data);
    void removeNode(const std::string& key);

    // Сохранение и загрузка
    void save(const std::string& filename) const;
    void load(const std::string& filename);

};



} // namespace dictionary