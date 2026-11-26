#include <gtest/gtest.h>

#include "dictionary.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <limits>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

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
               int& height) {
    if (!node) { height = 0; return true; }
    if ((lower && node->key <= *lower) || (upper && node->key >= *upper)) return false;
    int leftHeight = 0;
    int rightHeight = 0;
    if (!checkNode(node->left, lower, &node->key, leftHeight) ||
        !checkNode(node->right, &node->key, upper, rightHeight)) return false;
    height = 1 + std::max(leftHeight, rightHeight);
    return std::abs(leftHeight - rightHeight) <= 1 &&
           node->height == static_cast<std::uint64_t>(height);
}

bool isAVL(const dictionary::AVL_dictionary& dict) {
    int height = 0;
    return checkNode(dict.root(), nullptr, nullptr, height);
}

std::string makeKey(std::uint32_t value) {
    std::string word(7, 'a');
    for (int i = 6; i >= 0; --i) {
        word[i] = static_cast<char>('a' + (value % 26));
        value /= 26;
    }
    return word;
}

struct TemporaryFile {
    std::filesystem::path path;
    TemporaryFile() {
        static unsigned long long counter = 0;
        path = std::filesystem::temp_directory_path() /
               ("avl_stress_" +
                std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) +
                "_" + std::to_string(++counter) + ".bin");
    }
    ~TemporaryFile() {
        std::error_code error;
        std::filesystem::remove(path, error);
    }
};

TEST(Stress, AscendingInsertAndSearch) {
    constexpr int N = 20000;
    dictionary::AVL_dictionary dict;
    std::ostringstream expected;
    const std::string actual = captureOutput([&] {
        for (int i = 0; i < N; ++i) {
            dict.addNode(makeKey(i), static_cast<std::uint64_t>(i));
            expected << "OK\n";
            if (i % 1024 == 0) EXPECT_TRUE(isAVL(dict)) << "insert i=" << i;
        }
        for (int i = 0; i < N; ++i) {
            dict.searchNode(makeKey(i));
            expected << "OK: " << i << '\n';
        }
    });
    EXPECT_EQ(expected.str(), actual);
}

TEST(Stress, SaveLoadThousandsOfKeys) {
    constexpr int N = 5000;
    TemporaryFile file;
    dictionary::AVL_dictionary dict;
    captureOutput([&] {
        for (int i = 0; i < N; ++i) dict.addNode(makeKey(i), i);
    });
    ASSERT_TRUE(isAVL(dict));
    ASSERT_EQ("OK\n", captureOutput([&] { dict.save(file.path.string()); }));

    dictionary::AVL_dictionary restored;
    ASSERT_EQ("OK\n", captureOutput([&] { restored.load(file.path.string()); }));
    EXPECT_TRUE(isAVL(restored));

    std::ostringstream expected;
    for (int i = 0; i < N; ++i) expected << "OK: " << i << '\n';
    EXPECT_EQ(expected.str(), captureOutput([&] {
        for (int i = 0; i < N; ++i) restored.searchNode(makeKey(i));
    }));
}

}
