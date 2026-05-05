#include "MasterVocab.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>

static std::string csvQuote(const std::string& s) {
    bool needsQuotes = s.find_first_of(",\"\n\r") != std::string::npos;
    if (!needsQuotes) return s;

    std::string out = "\"";
    for (char c : s) {
        if (c == '"') out += "\"\""; 
        else out += c;
    }
    out += "\"";
    return out;
}


static std::vector<std::string> parseCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    bool inQuotes = false;

    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    field += '"'; ++i;
                }
                else {
                    inQuotes = false;
                }
            }
            else {
                field += c;
            }
        }
        else {
            if (c == ',') {
                fields.push_back(std::move(field));
                field.clear();
            }
            else if (c == '"' && field.empty()) {
                inQuotes = true;
            }
            else {
                field += c;
            }
        }
    }
    fields.push_back(std::move(field));
    return fields;
}

bool MasterVocab::load(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file) {
        std::cout << "No existing master vocab found (will create on save).\n";
        return true;
    }

    std::string line;
    bool firstLine = true;
    int loaded = 0;

    while (std::getline(file, line)) {
        if (firstLine) { firstLine = false; continue; }
        if (line.empty()) continue;

        auto fields = parseCsvLine(line);
        if (fields.size() < 3) continue;

        VocabEntry e;
        e.baseForm = fields[0];
        try { e.frequency = std::stoi(fields[1]); }
        catch (...) { continue; }
        e.meaning = fields[2];
        if (fields.size() > 3) e.example = fields[3];

        entries[e.baseForm] = std::move(e);
        loaded++;
    }

    std::cout << "Loaded " << loaded << " entries from master vocab.\n";
    return true;
}
bool MasterVocab::save(const std::string& filepath) const {
    std::ofstream file(filepath);
    if (!file) {
        std::cerr << "Failed to open " << filepath << " for writing.\n";
        return false;
    }

    file << "BaseForm,Frequency,Meaning,Example\n";

    std::vector<const VocabEntry*> sorted;
    sorted.reserve(entries.size());
    for (const auto& [_, e] : entries) sorted.push_back(&e);

    std::sort(sorted.begin(), sorted.end(),
        [](const VocabEntry* a, const VocabEntry* b) {
            return a->frequency > b->frequency;
        });

    for (const auto* entry : sorted) {
        file << csvQuote(entry->baseForm) << ','
            << entry->frequency << ','
            << csvQuote(entry->meaning) << ','
            << csvQuote(entry->example) << '\n';
    }

    std::cout << "Saved " << entries.size() << " entries to " << filepath << '\n';
    return true;
}

void MasterVocab::merge(const std::vector<VocabEntry>& newEntries) {
    newThisRun.clear();

    for (const auto& incoming : newEntries) {
        auto it = entries.find(incoming.baseForm);
        if (it == entries.end()) {
            entries[incoming.baseForm] = incoming;
            newThisRun.insert(incoming.baseForm);
        }
        else {
            it->second.frequency += incoming.frequency;
            if (!incoming.meaning.empty() && incoming.meaning != "—") {
                it->second.meaning = incoming.meaning;
            }
            if (!incoming.example.empty()) {
                it->second.example = incoming.example;
            }
        }
    }
}

std::vector<VocabEntry> MasterVocab::all() const {
    std::vector<VocabEntry> out;
    out.reserve(entries.size());
    for (const auto& [_, e] : entries) out.push_back(e);

    std::sort(out.begin(), out.end(),
        [](const VocabEntry& a, const VocabEntry& b) {
            return a.frequency > b.frequency;
        });
    return out;
}

std::vector<VocabEntry> MasterVocab::onlyNew() const {
    std::vector<VocabEntry> out;
    out.reserve(newThisRun.size());
    for (const auto& word : newThisRun) {
        auto it = entries.find(word);
        if (it != entries.end()) out.push_back(it->second);
    }
    return out;
}