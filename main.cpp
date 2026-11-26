#include <iostream>
#include <cstdint>
#include <string>
#include <cctype>
#include <filesystem>

#include "dictionary.hpp"

namespace fs = std::filesystem;

namespace{

bool keyValidation(const std::string& key){
    if (key.empty()){
        std::cerr << "ERROR: key cannot be empty\n";
        return false;
    }

    if (key.length() > 256) {
        std::cerr << "ERROR: onger than 256 characters\n";
        return false;
    }

    for (char ch : key){
        if (!std::isalpha(static_cast<unsigned char>(ch))){
            std::cerr << "ERROR: key contains a banned character: " << ch << '\n';
            return false;
        }
    }

    return true;
}

bool dataValidation(const std::string& input, std::uint64_t& data){
    if (input.empty()){
        std::cerr << "ERROR: data cannot be empty\n";
        return false;
    }

    if (input[0] == '-'){
        std::cerr << "ERROR: data cannot be negative\n";
        return false;
    }

    try {
        std::size_t pos = 0;
        unsigned long long parsed = std::stoull(input, &pos);

        if (pos != input.size()){
            std::cerr << "ERROR: data contains a banned character\n";
            return false;
        }

        data = static_cast<std::uint64_t>(parsed);
        return true;
    }

    catch (const std::invalid_argument&){
        std::cerr << "ERROR: data is not namber\n";
        return false;
    }
    catch (const std::out_of_range&){
        std::cerr << "ERROR: data exceeds 2^64-1\n";
        return false;
    }
}

bool pathValidation(const std::string& path, bool mast_exist){
    if (path.empty()){
        std::cerr << "ERROR: path cannot be empty\n";
        return false;
    }
    if (path.size() > 4096) {
        std::cerr << "ERROR: path is too long\n";
        return false;
    }

    std::error_code ec;
    bool exists = fs::exists(path, ec);

    if(ec) {
        std::cerr << "ERROR: failed to verify path:" << ec.message() << '\n';
        return false;
    }

    if (mast_exist){
        if (!exists) {
            std::cerr << "ERROR: file dots not exist: " << path << '\n';
            return false;
        }
        if (!fs::is_regular_file(path, ec)){
            std::cerr << "ERROR: this is not a regular file\n";
            return false;
        }
        std::ifstream test(path);
        if (!test.good()) {
            std::cerr << "ERROR: no permission to read the file\n";
            return false;
        }
    }
    else {
        if (exists && !fs::is_regular_file(path, ec)) {
            std::cerr << "ERROR: path is not a dir\n";
            return false;
        }
    }
    return true;
}
}


int main(){
    std::setlocale(LC_ALL, "C");
    std::string command;
    dictionary::AVL_dictionary dict{};
    std::string word, input_data;
    std::uint64_t data;

    while (std::cin >> command){

        if (command == "+"){
            std::cin >> word >> input_data;

            if (!keyValidation(word) || !dataValidation(input_data, data)){
                continue; 
            }

            dict.addNode(word, data);
        }
        else if (command == "-"){
            std::cin >> word;

            if (!keyValidation(word)){
                continue; 
            }

            dict.removeNode(word);
        }
        else if (command == "!"){
            std::string path;
            std::cin >> word >> path;

            if (!keyValidation(word)){
                continue; 
            }

            if (word == "Save"){
                if (!pathValidation(path, 0)){
                    continue; 
                }

                dict.save(path);
            }
            if (word == "Load"){
                if (!pathValidation(path, 1)){
                    continue; 
                }

                dict.load(path);
            }
        }
        else {
            if (!keyValidation(command)){
                continue; 
            }
            dict.searchNode(command);
        }
    }

    return 0;
}