#pragma once
#include <cctype>
#include <fstream>
#include <string>
#include <unordered_set>
#include <vector>

// Word list used to validate plays. If no list can be loaded the dictionary is "permissive" and accepts everything (so the game is still playable).
class Dictionary {
public:
    bool loadFirstAvailable(const std::vector<std::string>& paths) {
        for (const auto& p : paths)
            if (load(p)) { path_ = p; return true; }
        return false;
    }

    bool load(const std::string& path) {
        std::ifstream in(path);
        if (!in) return false;
        std::unordered_set<std::string> words;
        std::string line;
        while (std::getline(in, line)) {
            while (!line.empty() && std::isspace(static_cast<unsigned char>(line.back()))) line.pop_back();
            std::string up;
            bool good = true;
            for (char ch : line) {
                if (!std::isalpha(static_cast<unsigned char>(ch))) { good = false; break; }
                up += static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            }
            if (good && up.size() >= 2) words.insert(std::move(up));
        }
        if (words.size() < 1000) return false;  // clearly not a real word list
        words_ = std::move(words);
        loaded_ = true;
        return true;
    }

    bool isLoaded() const { return loaded_; }
    const std::string& path() const { return path_; }
    std::size_t size() const { return words_.size(); }
    const std::unordered_set<std::string>& words() const { return words_; }  // used by the computer player
    bool contains(const std::string& word) const { return !loaded_ || words_.count(word) > 0; }

private:
    std::unordered_set<std::string> words_;
    std::string path_;
    bool loaded_ = false;
};
