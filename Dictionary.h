#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include <mutex>

struct LookupDicResult {
    std::string furigana;
    std::string meanings;
};

class Dictionary {
public:
    bool load(const std::string& filepath);
    bool loadSentences(const std::string& filepath);
    std::string getMeaning(const std::string& word) const;
    std::string getSentence(const std::string& word) const;

private:
    std::unordered_map<std::string, LookupDicResult> entries;
    std::vector<std::string> sentenceList;
    mutable std::unordered_map<std::string, std::string> sentenceCache;
};