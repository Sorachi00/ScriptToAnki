// Dictionary.cpp - Simple, fast, low memory
#include "Dictionary.h"
#include <fstream>
#include <iostream>

bool Dictionary::load(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file) {
        std::cerr << "Cannot open " << filepath << std::endl;
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        size_t tab1 = line.find('\t');
        if (tab1 == std::string::npos) continue;

        size_t tab2 = line.find('\t', tab1 + 1);
        if (tab2 == std::string::npos) continue;

        std::string word = line.substr(0, tab1);
        std::string furigana = line.substr(tab1 + 1, tab2 - tab1 - 1);
        std::string meanings = line.substr(tab2 + 1);

        entries[word] = { furigana, meanings };
    }

    std::cout << "Loaded " << entries.size() << " entries" << std::endl;
    return true;
}


std::string Dictionary::getMeaning(const std::string& word) const {
    auto it = entries.find(word);
    return (it != entries.end()) ? it->second.meanings : "—";
}

bool Dictionary::loadSentences(const std::string& filepath)
{
    std::ifstream file(filepath);
    if (!file) {
        std::cerr << "Cannot open " << filepath << std::endl;
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        size_t tab1 = line.find('\t');
        if (tab1 == std::string::npos) continue;
        size_t tab2 = line.find('\t', tab1 + 1);
        if (tab2 == std::string::npos) continue;
        std::string sentence = line.substr(tab2 + 1);
        if (!sentence.empty()) {
            sentenceList.push_back(std::move(sentence));
        }
    }

    std::cout << "Loaded " << sentenceList.size() << " sentences" << std::endl;
    return true;
}

std::string Dictionary::getSentence(const std::string& word) const {
    if (word.empty()) return "";

    auto cached = sentenceCache.find(word);
    if (cached != sentenceCache.end()) {
        return cached->second;
    }


    for (const auto& sentence : sentenceList) {
        if (sentence.find(word) != std::string::npos) {
            sentenceCache[word] = sentence;
            return sentence;
        }
    }

    sentenceCache[word] = "";
    return ""; 
}