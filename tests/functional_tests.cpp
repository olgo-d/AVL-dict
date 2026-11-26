#include <gtest/gtest.h>

#include "dictionary.hpp"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>
#include <stdexcept>

namespace {

template <typename Action>
std::string captureOutput(Action&& action) {
    std::ostringstream output;
    std::streambuf* old = std::cout.rdbuf(output.rdbuf());
    try {
        std::forward<Action>(action)();
    } catch (...) {
        std::cout.rdbuf(old);
        throw;
    }
    std::cout.rdbuf(old);
    return output.str();
}

bool checkNode(const dictionary::Node* node,
               const std::string* lower,
               const std::string* upper,
               int& calculatedHeight) {
    if (node == nullptr) {
        calculatedHeight = 0;
        return true;
    }
    if ((lower != nullptr && !(node->key > *lower)) ||
        (upper != nullptr && !(node->key < *upper))) {
        return false;
    }

    int leftHeight = 0;
    int rightHeight = 0;
    if (!checkNode(node->left, lower, &node->key, leftHeight) ||
        !checkNode(node->right, &node->key, upper, rightHeight)) {
        return false;
    }
    const int diff = leftHeight - rightHeight;
    calculatedHeight = 1 + (leftHeight > rightHeight ? leftHeight : rightHeight);
    return diff >= -1 && diff <= 1 &&
           node->height == static_cast<std::uint64_t>(calculatedHeight);
}

bool isAVL(const dictionary::AVL_dictionary& dict) {
    int height = 0;
    return checkNode(dict.root(), nullptr, nullptr, height);
}

struct TemporaryFile {
    std::filesystem::path path;
    TemporaryFile() {
        static unsigned long long counter = 0;
        path = std::filesystem::temp_directory_path() /
               ("avl_test_" +
                std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) +
                "_" + std::to_string(++counter) + ".bin");
    }
    ~TemporaryFile() {
        std::error_code error;
        std::filesystem::remove(path, error);
    }
};

TEST(Functional, EmptyDictionary) {
    dictionary::AVL_dictionary dict;
    EXPECT_EQ("NoSuchWord\nNoSuchWord\n", captureOutput([&] {
        dict.searchNode("absent");
        dict.removeNode("absent");
    }));
    EXPECT_TRUE(isAVL(dict));
}

TEST(Functional, InsertSearchAndDuplicate) {
    dictionary::AVL_dictionary dict;
    EXPECT_EQ("OK\nOK: 7\nExist\nOK: 7\n", captureOutput([&] {
        dict.addNode("apple", 7);
        dict.searchNode("apple");
        dict.addNode("apple", 999);
        dict.searchNode("apple");
    }));
    EXPECT_TRUE(isAVL(dict));
}

// The format currently used by dictionary.cpp is:
// [uint64_t number_of_records] and, for each record,
// [uint16_t key_length][key bytes][uint64_t value].
// If you change the serialization format, update this test helper.
void writeTestFile(
    const std::filesystem::path& path,
    std::uint64_t countInHeader,
    const std::vector<std::pair<std::string, std::uint64_t>>& records,
    bool appendExtraByte = false
) {
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(&countInHeader), sizeof(countInHeader));
    for (const auto& [key, value] : records) {
        const auto length = static_cast<std::uint16_t>(key.size());
        file.write(reinterpret_cast<const char*>(&length), sizeof(length));
        file.write(key.data(), static_cast<std::streamsize>(length));
        file.write(reinterpret_cast<const char*>(&value), sizeof(value));
    }
    if (appendExtraByte) file.put('!');
    if (!file) throw std::runtime_error("Could not create test binary file");
}

TEST(Functional, SaveEmptyDictionary) {
    dictionary::AVL_dictionary dict;
    TemporaryFile file;
    EXPECT_EQ("OK\n", captureOutput([&] { dict.save(file.path.string()); }));
    ASSERT_TRUE(std::filesystem::is_regular_file(file.path));

    std::ifstream input(file.path, std::ios::binary);
    ASSERT_TRUE(input.is_open());
    std::uint64_t count = 1;
    ASSERT_TRUE(static_cast<bool>(input.read(reinterpret_cast<char*>(&count), sizeof(count))));
    EXPECT_EQ(0u, count);
    EXPECT_EQ(std::char_traits<char>::eof(), input.peek());
}

TEST(Functional, SaveLoadRoundTrip) {
    dictionary::AVL_dictionary source;
    TemporaryFile file;
    captureOutput([&] {
        source.addNode("Apple", 0);
        source.addNode("apple", 42);
        source.addNode("banana", std::numeric_limits<std::uint64_t>::max());
    });
    ASSERT_EQ("OK\n", captureOutput([&] { source.save(file.path.string()); }));

    dictionary::AVL_dictionary restored;
    EXPECT_EQ("OK\n", captureOutput([&] { restored.load(file.path.string()); }));
    EXPECT_EQ("OK: 0\nOK: 42\nOK: 18446744073709551615\n", captureOutput([&] {
        restored.searchNode("Apple");
        restored.searchNode("apple");
        restored.searchNode("banana");
    }));
    EXPECT_TRUE(isAVL(restored));
}

TEST(Functional, LoadReplacesPreviousDictionary) {
    TemporaryFile file;
    dictionary::AVL_dictionary source;
    captureOutput([&] { source.addNode("new", 91); });
    ASSERT_EQ("OK\n", captureOutput([&] { source.save(file.path.string()); }));

    dictionary::AVL_dictionary target;
    captureOutput([&] { target.addNode("old", 7); });
    EXPECT_EQ("OK\n", captureOutput([&] { target.load(file.path.string()); }));
    EXPECT_EQ("NoSuchWord\nOK: 91\n", captureOutput([&] {
        target.searchNode("old");
        target.searchNode("new");
    }));
    EXPECT_TRUE(isAVL(target));
}

TEST(Functional, LoadEmptyClearsPreviousDictionary) {
    TemporaryFile file;
    dictionary::AVL_dictionary empty;
    ASSERT_EQ("OK\n", captureOutput([&] { empty.save(file.path.string()); }));

    dictionary::AVL_dictionary target;
    captureOutput([&] { target.addNode("word", 10); });
    EXPECT_EQ("OK\n", captureOutput([&] { target.load(file.path.string()); }));
    EXPECT_EQ("NoSuchWord\n", captureOutput([&] { target.searchNode("word"); }));
    EXPECT_EQ(nullptr, target.root());
}

TEST(Functional, LoadMissingFileDoesNotChangeDictionary) {
    TemporaryFile missing;
    dictionary::AVL_dictionary dict;
    captureOutput([&] { dict.addNode("keep", 13); });

    const auto result = captureOutput([&] { dict.load(missing.path.string()); });
    EXPECT_EQ(0u, result.rfind("ERROR:", 0));
    EXPECT_EQ("OK: 13\n", captureOutput([&] { dict.searchNode("keep"); }));
    EXPECT_TRUE(isAVL(dict));
}

TEST(Functional, LoadTruncatedFileDoesNotChangeDictionary) {
    TemporaryFile file;
    writeTestFile(file.path, 1, {});  // Header promises one record, but none follows.
    dictionary::AVL_dictionary dict;
    captureOutput([&] { dict.addNode("keep", 13); });

    const auto result = captureOutput([&] { dict.load(file.path.string()); });
    EXPECT_EQ(0u, result.rfind("ERROR:", 0));
    EXPECT_EQ("OK: 13\n", captureOutput([&] { dict.searchNode("keep"); }));
    EXPECT_TRUE(isAVL(dict));
}

TEST(Functional, LoadDuplicateKeyDoesNotChangeDictionary) {
    TemporaryFile file;
    writeTestFile(file.path, 2, {{"dup", 1}, {"dup", 2}});
    dictionary::AVL_dictionary dict;
    captureOutput([&] { dict.addNode("keep", 13); });

    const auto result = captureOutput([&] { dict.load(file.path.string()); });
    EXPECT_EQ(0u, result.rfind("ERROR:", 0));
    EXPECT_EQ("OK: 13\nNoSuchWord\n", captureOutput([&] {
        dict.searchNode("keep");
        dict.searchNode("dup");
    }));
    EXPECT_TRUE(isAVL(dict));
}

TEST(Functional, LoadInvalidKeyDoesNotChangeDictionary) {
    TemporaryFile file;
    writeTestFile(file.path, 1, {{"bad7", 5}});
    dictionary::AVL_dictionary dict;
    captureOutput([&] { dict.addNode("keep", 13); });

    const auto result = captureOutput([&] { dict.load(file.path.string()); });
    EXPECT_EQ(0u, result.rfind("ERROR:", 0));
    EXPECT_EQ("OK: 13\n", captureOutput([&] { dict.searchNode("keep"); }));
    EXPECT_TRUE(isAVL(dict));
}

TEST(Functional, LoadExtraBytesDoesNotChangeDictionary) {
    TemporaryFile file;
    writeTestFile(file.path, 0, {}, true);
    dictionary::AVL_dictionary dict;
    captureOutput([&] { dict.addNode("keep", 13); });

    const auto result = captureOutput([&] { dict.load(file.path.string()); });
    EXPECT_EQ(0u, result.rfind("ERROR:", 0));
    EXPECT_EQ("OK: 13\n", captureOutput([&] { dict.searchNode("keep"); }));
    EXPECT_TRUE(isAVL(dict));
}

TEST(Functional, SaveLoadMaxLengthKey) {
    TemporaryFile file;
    dictionary::AVL_dictionary source;
    const std::string longKey(256, 'Z');
    captureOutput([&] { source.addNode(longKey, 456); });
    ASSERT_EQ("OK\n", captureOutput([&] { source.save(file.path.string()); }));

    dictionary::AVL_dictionary restored;
    EXPECT_EQ("OK\n", captureOutput([&] { restored.load(file.path.string()); }));
    EXPECT_EQ("OK: 456\n", captureOutput([&] { restored.searchNode(longKey); }));
    EXPECT_TRUE(isAVL(restored));
}

}
