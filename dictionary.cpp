#include <string>
#include <cstdint>
#include <cstdio>
#include <algorithm>
#include <iostream>
#include <fstream>
#include <iosfwd>
#include <stdexcept>
#include <utility>

#include "dictionary.hpp"

namespace dictionary{

std::uint64_t AVL_dictionary::getHeight(const Node* node) const{
    if (node == nullptr){
        return 0;
    }

    return node->height;
}
int AVL_dictionary::getBalance(const Node* node) const{
    if (node == nullptr){
        return 0;
    }

    return static_cast<int>(getHeight(node->left)) - static_cast<int>(getHeight(node->right));
}
void AVL_dictionary::updateHeight(Node* node){   
    if (node == nullptr){
        return;
    }
    
    node->height = 1 + std::max(getHeight(node->left), getHeight(node->right));
    return;
}

Node* AVL_dictionary::init(const std::string& key, std::uint64_t data){
    Node* new_node;
    new_node = new Node{key, data, 1, nullptr, nullptr};
    return new_node;
}

Node* AVL_dictionary::rotateRight(Node* node){
    Node* child = node->left;

    node->left = child->right;
    child->right = node;

    updateHeight(node);
    updateHeight(child);

    return child;
}
Node* AVL_dictionary::rotateLeft(Node* node){
    Node* child = node->right;

    node->right = child->left;
    child->left = node;

    updateHeight(node);
    updateHeight(child);

    return child;
}

Node* AVL_dictionary::balance(Node* node){
    if (node == nullptr){
        return nullptr;
    }
    updateHeight(node);
    int balance = getBalance(node);
    int balance_left = getBalance(node->left);
    int balance_right = getBalance(node->right);

    if (balance == 2 && balance_left >= 0){
        node = rotateRight(node);
    }
    else if (balance == 2 && balance_left < 0){
        node->left = rotateLeft(node->left);
        node = rotateRight(node);
    }
    else if (balance == -2 && balance_right <= 0){
        node = rotateLeft(node);
    }
    else if (balance == -2 && balance_right > 0){
        node->right = rotateRight(node->right);
        node = rotateLeft(node);
    }

    return node;
}

Node* AVL_dictionary::insert(
        Node* node,
        const std::string& key,
        std::uint64_t data,
        bool& inserted
){
    if (node == nullptr){
        inserted = true;
        return init(key, data);
    }
    if (node->key == key){
        inserted = false;
        return node;
    }
    if (key < node->key){
        node->left = insert(node->left, key, data, inserted);
    }
    else{
        node->right = insert(node->right, key, data, inserted);
    }

    return balance(node);
}

Node* AVL_dictionary::findMin(Node* node) const{
    if (node->left == nullptr){
        return node;
    }
    return findMin(node->left);
}

Node* AVL_dictionary::removeMin(Node* node){
    if (node->left == nullptr){
        Node* right = node->right;
        delete node;
        return right;
    }

    node->left = removeMin(node->left);

    return balance(node);
}

Node* AVL_dictionary::remove(
        Node* node,
        const std::string& key,
        bool& removed
){
    if (node == nullptr){
        removed = false;
        return nullptr;
    }
    if (key < node->key){
        node->left = remove(node->left, key, removed);
    }
    else if (key > node->key){
        node->right = remove(node->right, key, removed);
    }
    else{
        removed = true;

        if (node->left == nullptr){
            Node* right = node->right;
            delete node;
            return right;
        }
        else if(node->right == nullptr){
            Node* left = node->left;
            delete node;
            return left;
        }
        else {
            Node* node_min = findMin(node->right);

            node->key = node_min->key;
            node->data = node_min->data;

            node->right = removeMin(node->right);
        }
    }
    return balance(node);
}


Node* AVL_dictionary::search(Node* node, const std::string& key) const {
    if (node == nullptr){
        return nullptr;
    }
    if (node->key < key){
        return search(node->right, key);
    }
    if (node->key > key){
        return search(node->left, key);
    }
    return node;
}

void AVL_dictionary::searchNode(const std::string& key){
    auto node = search(root_, key);

    if (node == nullptr){
        std::cout << "NoSuchWord\n";
        return;
    }

    std::cout << "OK: " << node->data << '\n';
    return;
}

void AVL_dictionary::clear(Node* node){
    if (node == nullptr){
        return;
    }
    clear(node->left);
    clear(node->right);

    delete node;
}

AVL_dictionary::AVL_dictionary() : root_(nullptr) {}

AVL_dictionary::~AVL_dictionary(){
    clear(root_);
    root_ = nullptr;
}

void AVL_dictionary::addNode(const std::string& key, std::uint64_t data){
    bool inserted{};
    root_ = insert(root_, key, data, inserted);

    if (inserted == false){
        std::cout << "Exist\n";
        return;
    }

    std::cout << "OK\n";
}

void AVL_dictionary::removeNode(const std::string& key){
    bool removed{};
    root_ = remove(root_, key, removed);

    if (removed == false){
        std::cout << "NoSuchWord\n";
        return;
    }

    std::cout << "OK\n";
}

std::uint64_t AVL_dictionary::countNodes(const Node* node) const{
    if (node == nullptr){
        return 0;
    }

    return 1 + countNodes(node->left) + countNodes(node->right);
}

void AVL_dictionary::treeSave(const Node* node, std::ofstream& filename) const {
    if (node == nullptr || !filename){
        return;
    }
    // зачем эта проверка 
    if (node->key.empty() || node->key.size() > 256){
        filename.setstate(std::ios::failbit);
        return;
    }
    std::uint16_t size = static_cast<std::uint16_t>(node->key.size());
    filename.write(reinterpret_cast<const char*>(&size), sizeof(size));
    filename.write((node->key.data()), size);
    filename.write(reinterpret_cast<const char*>(&(node->data)), sizeof(uint64_t));

    treeSave(node->left, filename);
    treeSave(node->right, filename);
}
void AVL_dictionary::save(const std::string& filename) const{
    std::ofstream ofs(filename, std::ios::out | std::ios::binary);

    if (!(ofs.is_open())){
        std::cout << "ERROR: Failed to open file\n";
        return;
    }

    std::uint64_t count = countNodes(root_);
    ofs.write(
        reinterpret_cast<const char*>(&count),
        sizeof(count)
    );

    treeSave(root_, ofs);

    ofs.close();

    if(!ofs){
        std::remove(filename.c_str());
        std::cout << "ERROR: Failed to write to file\n";
        return;
    }

    std::cout << "OK\n";
}

Node* AVL_dictionary::root() const{
    return root_;
}

void AVL_dictionary::load(const std::string& filename){
    std::ifstream ifs(filename, std::ios::in | std::ios::binary);

    if (!(ifs.is_open())){
        std::cout << "ERROR: File not faund\n";
        return;
    }

    try {
        std::uint64_t count{};

        if (!ifs.read(
            reinterpret_cast<char*>(&count),
            sizeof(count)
        )){
            throw std::runtime_error("Invalid file header");
        }

        AVL_dictionary load_dict{};

        for (std::uint64_t i = 0; i < count; ++i){
            std::uint16_t size{};

            if (!ifs.read(
                reinterpret_cast<char*>(&size),
                sizeof(size)
            )){
                throw std::runtime_error("Incomplete file");
            }

            if (size == 0 || size > 256){
                throw std::runtime_error("Invalid key length");
            }

            std::string key(size, '\0');

            if (!ifs.read(key.data(), size)){
                throw std::runtime_error("Incomplete file");
            }

            for (char c : key){
                bool latin =
                    (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z');

                if (!latin){
                    throw std::runtime_error("Invalid key");
                }
            }

            std::uint64_t data{};

            if (!ifs.read(
                reinterpret_cast<char*>(&data),
                sizeof(data)
            )){
                throw std::runtime_error("Incomplete file");
            }

            bool inserted{};

            load_dict.root_ = load_dict.insert(
                load_dict.root_,
                key,
                data,
                inserted
            );

            if (!inserted){
                throw std::runtime_error("Duplicate key");
            }
        }

        char extra;
        if (ifs.read(&extra, 1)){
            throw std::runtime_error("Unexpected data in file");
        }

        if (!ifs.eof()){
            throw std::runtime_error("Failed to read file");
        }

        std::swap(root_, load_dict.root_);

        std::cout << "OK\n";
    }
    catch (const std::exception& error){
        std::cout << "ERROR: " << error.what() << '\n';
    }
}


} // namespace dictionary