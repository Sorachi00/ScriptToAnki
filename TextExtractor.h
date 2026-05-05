#pragma once
#include <string>

class TextExtractor
{
public:
	int GetText(std::string path, std::string &text);
	int ExtractJapaneseFromText(std::string text, std::string &japaneseText);
	int AnalyzeText(std::string text, std::string& analyzedText);
	int PreProcessText(std::string text, std::string& preProcessedText);
	int PosProcessText(std::string text, std::string& posProcessedText, bool removeParticles, bool removeKandoushi, bool removeJodoushi, bool removeFiller);
};

