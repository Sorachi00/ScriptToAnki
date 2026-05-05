#include "TextExtractor.h"
#include <iostream>
#include <filesystem>
#include <fstream>
#include <Windows.h>
#include <codecvt>
#include <mecab/mecab.h>
#include <sstream>
#include <unordered_set>
#include "Dictionary.h"
#include "MasterVocab.h"

namespace fs = std::filesystem;


bool isJapaneseUTF8(const unsigned char* bytes, size_t remaining, size_t& bytesConsumed) {
    if (remaining < 3) {
        return false; 
    }

    if (bytes[0] == 0xE3) {
        const unsigned char b1 = bytes[1];
        const unsigned char b2 = bytes[2];

        //small hiragana ranges (reject)
        if (b1 == 0x81 && (b2 == 0x81 || b2 == 0x83 || b2 == 0x85 ||
            b2 == 0x87 || b2 == 0x89 || b2 == 0xA3)) {
            return false;
        }
        if (b1 == 0x82 && (b2 == 0x83 || b2 == 0x85 || b2 == 0x87 ||
            b2 == 0x8E || b2 == 0x95 || b2 == 0x96)) {
            return false;
        }

        //small katakana ranges (reject)
        if (b1 == 0x82 && (b2 == 0xA1 || b2 == 0xA3 || b2 == 0xA5 ||
            b2 == 0xA7 || b2 == 0xA9)) {
            return false;
        }
        if (b1 == 0x83 && (b2 == 0x83 || b2 == 0xA3 || b2 == 0xA5 ||
            b2 == 0xA7 || b2 == 0xAE || b2 == 0xB5 ||
            b2 == 0xB6)) {
            return false;
        }

        // normal hiragana and katakana ranges (accept) 
        if ((b1 == 0x81) ||
            (b1 == 0x82) ||
            (b1 == 0x83)) {
            bytesConsumed = 3;
            return true;
        }
    }

    if (bytes[0] >= 0xE4 && bytes[0] <= 0xE9) {
        bytesConsumed = 3;
        return true;
    }

    return false;
}

static std::string extractField(const std::string& line, size_t index) {
    const auto tab = line.find('\t');
    if (tab == std::string::npos) return "";

    size_t start = tab + 1;
    for (size_t i = 0; i < index; ++i) {
        const auto comma = line.find(',', start);
        if (comma == std::string::npos) return "";
        start = comma + 1;
    }
    const auto end = line.find(',', start);
    return (end == std::string::npos) ? line.substr(start)
        : line.substr(start, end - start);
}

int TextExtractor::GetText(std::string path, std::string& text)
{
	std::ifstream inFile;
	for (const auto& entry : fs::directory_iterator(path)) {
		std::cout << "Extracting text from: " << std::endl;
		std::cout << entry.path() << std::endl;
		inFile.open(entry.path());
		std::string str;
		while (std::getline(inFile, str)) {
			text += str;
			text.push_back('\n');
		}

		inFile.close();
	}
	return 0;
}

int TextExtractor::ExtractJapaneseFromText(std::string text, std::string& japaneseText)
{
    const unsigned char* bytes = reinterpret_cast<const unsigned char*>(text.c_str());
    size_t len = text.length();

    for (size_t i = 0; i < len; ) {
        size_t bytesConsumed = 0;
        size_t remaining = len - i;

        if (isJapaneseUTF8(&bytes[i], remaining, bytesConsumed)) {
            japaneseText.append(text, i, bytesConsumed);
            i += bytesConsumed;
        }
        else {
            // Skip non-Japanese character
            if (bytes[i] == '\n') {
                japaneseText.push_back('\n');
                i += 1;
            }
            else if ((bytes[i] & 0x80) == 0) {
                i += 1;
            }
            else if ((bytes[i] & 0xE0) == 0xC0) {
                i += 2;
            }
            else if ((bytes[i] & 0xF0) == 0xE0) {
                i += 3;
            }
            else if ((bytes[i] & 0xF8) == 0xF0) {
                i += 4;
            }
            else {
                i += 1;
            }
        }
    }
    return 0;
}

int TextExtractor::AnalyzeText(std::string text, std::string& analyzedText)
{
    std::cout << "MeCab version: " << MeCab::Tagger::version() << std::endl;
    MeCab::Tagger* tagger = MeCab::createTagger("");

    if (!tagger) {
        std::cerr << "Failed to create MeCab tagger: " << MeCab::getLastError() << std::endl;
        return 1;
    }

    const char* result = tagger->parse(text.c_str());

    analyzedText.assign(result);

    return 0;
}

int TextExtractor::PreProcessText(std::string text, std::string& preProcessedText)
{
    std::stringstream ss(text);
    std::string item;
    std::vector<std::string> parts;
    std::unordered_map<std::string, int> counts;

    while (std::getline(ss, item, '\n')) {
        parts.push_back(item);
        counts[item]++;
    }

    std::vector<std::pair<std::string, int>> sorted(counts.begin(), counts.end());
    std::sort(std::begin(parts), std::end(parts));
    auto it = std::unique(std::begin(parts), std::end(parts));

    std::sort(sorted.begin(), sorted.end(),
        [](const auto& a, const auto& b) {
            return a.second > b.second;
        });

    parts.erase(it, parts.end());

    for (const auto& [line, count] : counts) {
        preProcessedText += std::to_string(count);
        preProcessedText += '\t';
        preProcessedText += line;
        preProcessedText += '\n';
    }

    return 0;
}

static bool splitCountAndLine(const std::string& full, int& count, std::string& rest) {
    size_t firstTab = full.find('\t');
    if (firstTab == std::string::npos) return false;

    try {
        count = std::stoi(full.substr(0, firstTab));
    }
    catch (...) {
        return false;
    }

    rest = full.substr(firstTab + 1);
    return true;
}


int TextExtractor::PosProcessText(std::string text, std::string& posProcessedText, bool removeParticles, bool removeKandoushi, bool removeJodoushi, bool removeFiller)
{
    std::cout << "PosProcessText input size: " << text.size() << " bytes\n";

    std::stringstream ss(text);
    std::string item;
    std::vector<std::pair<int, std::string>> parts;

    int totalLines = 0;
    int splitFailed = 0;

    while (std::getline(ss, item, '\n')) {
        if (item.empty()) continue;
        totalLines++;

        int count;
        std::string mecabLine;
        if (!splitCountAndLine(item, count, mecabLine)) {
            splitFailed++;
            if (splitFailed <= 3) {
                std::cout << "Split FAILED on: [" << item.substr(0, 50) << "]\n";
            }
            continue;
        }

        if (mecabLine.empty()) continue;
        if (mecabLine.back() == '*') continue;

        const auto tab = mecabLine.find('\t');
        if (tab == 3) {
            const unsigned char b0 = static_cast<unsigned char>(mecabLine[0]);
            const unsigned char b1 = static_cast<unsigned char>(mecabLine[1]);
            if (b0 == 0xE3 && (b1 == 0x81 || b1 == 0x82 || b1 == 0x83)) {
                continue;
            }
        }
        parts.push_back({ count, mecabLine });
    }

    std::cout << "Lines read: " << totalLines
        << ", split failed: " << splitFailed
        << ", parts: " << parts.size() << "\n";
    const std::string particle = "\xE5\x8A\xA9\xE8\xA9\x9E";              // 助詞
    const std::string kandoushi = "\xE6\x84\x9F\xE5\x8B\x95\xE8\xA9\x9E";  // 感動詞
    const std::string jodoushi = "\xE5\x8A\xA9\xE5\x8B\x95\xE8\xA9\x9E";  // 助動詞
    const std::string filler = "\xE3\x83\x95\xE3\x82\xA3\xE3\x83\xA9\xE3\x83\xBC"; // フィラー


    auto dropContaining = [&](const std::string& needle) {
        parts.erase(
            std::remove_if(parts.begin(), parts.end(),
                [&needle](const std::pair<int, std::string>& p) {
                    return p.second.find(needle) != std::string::npos;
                }),
            parts.end());
        };

    if (removeJodoushi)  dropContaining(jodoushi);
    if (removeParticles) dropContaining(particle);
    if (removeKandoushi) dropContaining(kandoushi);
    if (removeFiller)    dropContaining(filler);

    // Deduplicate by base form, but SUM counts when duplicates appear
    std::unordered_map<std::string, std::pair<int, std::string>> byBase;
    for (const auto& [count, line] : parts) {
        const std::string base = extractField(line, 6);
        if (base.empty() || base == "*") continue;

        auto it = byBase.find(base);
        if (it == byBase.end()) {
            byBase[base] = { count, line };
        }
        else {
            it->second.first += count; 
        }
    }

    // Convert back to vector and sort by count (descending) (there is probably a better way to do this)
    std::vector<std::pair<int, std::string>> deduped;
    deduped.reserve(byBase.size());
    for (const auto& [base, pair] : byBase) {
        deduped.push_back(pair);
    }
    std::sort(deduped.begin(), deduped.end(),
        [](const auto& a, const auto& b) {
            return a.first > b.first;
        });

    parts = std::move(deduped);

    Dictionary dic;
    if (!dic.load("jmdict.tsv")) return -1;
    if (!dic.loadSentences("jpn_sentences.tsv")) return -1;

    std::cout << " Getting meaning" << std::endl;

    for (const auto& [count, line] : parts) {
        const std::string baseForm = extractField(line, 6);
        if (baseForm.empty() || baseForm == "*") continue;

        std::string meaning = dic.getMeaning(baseForm);
        std::string example = dic.getSentence(baseForm);

        posProcessedText += std::to_string(count);
        posProcessedText += '\t';
        posProcessedText += baseForm;
        posProcessedText += '\t';
        posProcessedText += meaning;
        posProcessedText += '\t';
        posProcessedText += example;
        posProcessedText += '\n';
    }

    return 0;
}

