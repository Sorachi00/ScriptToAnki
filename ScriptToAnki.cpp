
#include <iostream>
#include "TextExtractor.h"
#include <Windows.h>
#include <mecab/mecab.h>
#include <filesystem>
#include <fstream>
#include "MasterVocab.h"
static std::vector<VocabEntry> parsePosProcessedOutput(const std::string& text) {
    std::vector<VocabEntry> out;
    std::stringstream ss(text);
    std::string line;

    while (std::getline(ss, line, '\n')) {
        if (line.empty()) continue;

        size_t t1 = line.find('\t');
        if (t1 == std::string::npos) continue;
        size_t t2 = line.find('\t', t1 + 1);
        if (t2 == std::string::npos) continue;
        size_t t3 = line.find('\t', t2 + 1);

        VocabEntry e;
        try { e.frequency = std::stoi(line.substr(0, t1)); }
        catch (...) { continue; }

        e.baseForm = line.substr(t1 + 1, t2 - t1 - 1);

        if (t3 == std::string::npos) {
            e.meaning = line.substr(t2 + 1);
        }
        else {
            e.meaning = line.substr(t2 + 1, t3 - t2 - 1);
            e.example = line.substr(t3 + 1);
        }

        if (e.baseForm.empty()) continue;
        out.push_back(std::move(e));
    }
    return out;
}

int main()
{
    SetConsoleOutputCP(CP_UTF8);

    TextExtractor te;
    std::string raw, japanese, analyzed, preprocessed, posProcessed;

    if (te.GetText("C:/Users/tmkuh/ScriptToAnki/x64/Debug/Text", raw) != 0) return 1;
    te.ExtractJapaneseFromText(raw, japanese);
    te.AnalyzeText(japanese, analyzed);
    te.PreProcessText(analyzed, preprocessed);
    te.PosProcessText(preprocessed, posProcessed, true, true, true, true);

    std::vector<VocabEntry> newEntries = parsePosProcessedOutput(posProcessed);
    std::cout << "This run produced " << newEntries.size() << " unique words.\n";

    MasterVocab master;
    master.load("master_vocab.csv");

    size_t before = master.size();
    master.merge(newEntries);
    size_t after = master.size();

    std::cout << "Master vocab: " << before << " → " << after
        << " (" << (after - before) << " new this run)\n";

    master.save("master_vocab.csv");

    std::ofstream anki("anki_all.csv");
    for (const auto& e : master.all()) {
        anki << e.baseForm << ',' << e.frequency << ',' << e.meaning << ',' << e.example << '\n';
    }

    std::ofstream anki2("anki_only_new.csv");
    for (const auto& e : master.onlyNew()) {
        anki2 << e.baseForm << ',' << e.frequency << ',' << e.meaning << ',' << e.example << '\n';
    }

    return 0;
}
