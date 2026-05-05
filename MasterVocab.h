#pragma once
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct VocabEntry {
    std::string baseForm;
    std::string meaning;
    std::string example; 
    int frequency = 0;
};

class MasterVocab {
public:
    bool load(const std::string& filepath);

    bool save(const std::string& filepath) const;

    void merge(const std::vector<VocabEntry>& newEntries);

    const std::unordered_set<std::string>& newlyAdded() const { return newThisRun; }

    std::vector<VocabEntry> all() const;

    std::vector<VocabEntry> onlyNew() const;

    size_t size() const { return entries.size(); }

private:
    std::unordered_map<std::string, VocabEntry> entries;
    std::unordered_set<std::string> newThisRun;
};