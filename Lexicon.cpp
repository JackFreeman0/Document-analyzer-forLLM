#include "Lexicon.hpp"

#include <cctype>
#include <filesystem>
#include <fstream>
#include <vector>

namespace {

std::vector<std::string> parseCsvRow(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    bool inQuotes = false;

    for (size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];

        if (ch == '"') {
            if (inQuotes && i + 1 < line.size() && line[i + 1] == '"') {
                current.push_back('"');
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (ch == ',' && !inQuotes) {
            fields.push_back(current);
            current.clear();
        } else {
            current.push_back(ch);
        }
    }

    fields.push_back(current);
    return fields;
}

std::string trim(const std::string& value) {
    size_t start = 0;
    while (start < value.size() && std::isspace(static_cast<unsigned char>(value[start]))) {
        ++start;
    }

    size_t end = value.size();
    while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1]))) {
        --end;
    }

    return value.substr(start, end - start);
}

std::string normalizeKey(const std::string& value) {
    std::string out;
    out.reserve(value.size());
    for (unsigned char ch : value) {
        if (std::isalnum(ch)) {
            out.push_back(static_cast<char>(std::tolower(ch)));
        }
    }
    return out;
}

std::vector<std::string> defaultLexiconCandidates() {
    std::vector<std::string> candidates;

#ifdef PROJECT_SOURCE_DIR
    const std::filesystem::path sourceDir(PROJECT_SOURCE_DIR);
    candidates.push_back((sourceDir / "US English word info.csv").string());
    candidates.push_back((sourceDir / "text" / "US English word info.csv").string());
    candidates.push_back((sourceDir / "build" / "text" / "US English word info.csv").string());
#endif

    const std::filesystem::path current = std::filesystem::current_path();
    candidates.push_back((current / "US English word info.csv").string());
    candidates.push_back((current / "text" / "US English word info.csv").string());
    candidates.push_back((current / "build" / "text" / "US English word info.csv").string());
    candidates.push_back((current / ".." / "US English word info.csv").string());
    candidates.push_back((current / ".." / "text" / "US English word info.csv").string());
    candidates.push_back((current / ".." / "build" / "text" / "US English word info.csv").string());

    return candidates;
}

}  

Lexicon::Lexicon() {
    for (const std::string& candidate : defaultLexiconCandidates()) {
        if (std::filesystem::exists(candidate) && loadcsv(candidate) > 0) {
            break;
        }
    }
}

Lexicon::~Lexicon() = default;

Lexicon& Lexicon::getInstance() {
    static Lexicon instance;
    return instance;
}

std::string Lexicon::normalizeWord(const std::string& word) {
    std::string out;
    out.reserve(word.size());
    for (unsigned char ch : word) {
        if (std::isalpha(ch)) {
            out.push_back(static_cast<char>(std::tolower(ch)));
        }
    }
    return out;
}

PARTS_OF_SPEECH Lexicon::parsePartOfSpeech(const std::string& value) {
    const std::string key = normalizeKey(value);

    if (key == "adjective" || key == "adj") return PARTS_OF_SPEECH::ADJECTIVE;
    if (key == "adverb" || key == "adv") return PARTS_OF_SPEECH::ADVERB;
    if (key == "article" || key == "art") return PARTS_OF_SPEECH::ARTICLE;
    if (key == "conjunction" || key == "conj") return PARTS_OF_SPEECH::CONJUNCTION;
    if (key == "determiner" || key == "det") return PARTS_OF_SPEECH::DETERMINER;
    if (key == "interjection" || key == "interj") return PARTS_OF_SPEECH::INTERJECTION;
    if (key == "letter" || key == "ltr") return PARTS_OF_SPEECH::LETTER;
    if (key == "name" || key == "propn") return PARTS_OF_SPEECH::NAME;
    if (key == "not") return PARTS_OF_SPEECH::NOT;
    if (key == "noun" || key == "n") return PARTS_OF_SPEECH::NOUN;
    if (key == "number" || key == "num") return PARTS_OF_SPEECH::NUMBER;
    if (key == "preposition" || key == "prep") return PARTS_OF_SPEECH::PREPOSITION;
    if (key == "pronoun" || key == "pron") return PARTS_OF_SPEECH::PRONOUN;
    if (key == "verb" || key == "v") return PARTS_OF_SPEECH::VERB;

    return PARTS_OF_SPEECH::UNKNOWN;
}

int Lexicon::loadcsv(std::string filename) {
    std::ifstream fin(filename);
    if (!fin.is_open()) {
        return 0;
    }

    words.clear();

    std::string line;
    if (!std::getline(fin, line)) {
        return 0;
    }

    const std::vector<std::string> header = parseCsvRow(line);
    int wordColumn = -1;
    int stopColumn = -1;
    int posColumn = -1;

    for (int i = 0; i < static_cast<int>(header.size()); ++i) {
        const std::string key = normalizeKey(header[i]);
        if (key == "word") {
            wordColumn = i;
        } else if (key == "stopwords") {
            stopColumn = i;
        } else if (key == "dompossubtlex") {
            posColumn = i;
        }
    }

    if (wordColumn < 0 || stopColumn < 0 || posColumn < 0) {
        return 0;
    }

    int loaded = 0;
    while (std::getline(fin, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (line.empty()) {
            continue;
        }

        const std::vector<std::string> fields = parseCsvRow(line);
        if (wordColumn >= static_cast<int>(fields.size())
            || stopColumn >= static_cast<int>(fields.size())
            || posColumn >= static_cast<int>(fields.size())) {
            continue;
        }

        const std::string word = trim(fields[wordColumn]);
        const std::string stopValue = trim(fields[stopColumn]);
        const std::string posValue = trim(fields[posColumn]);

        if (addWord(word, stopValue == "1", parsePartOfSpeech(posValue))) {
            ++loaded;
        }
    }

    return loaded;
}

bool Lexicon::addWord(std::string word, bool isstop, PARTS_OF_SPEECH wordtype) {
    const std::string normalized = normalizeWord(word);
    if (normalized.empty() || words.find(normalized) != words.end()) {
        return false;
    }

    words.emplace(normalized, WordInfo{isstop, wordtype});
    return true;
}

bool Lexicon::isStopWord(std::string word) const {
    const auto it = words.find(normalizeWord(word));
    if (it == words.end()) {
        return false;
    }

    return it->second.isStop;
}

PARTS_OF_SPEECH Lexicon::gettype(std::string word) const {
    const auto it = words.find(normalizeWord(word));
    if (it == words.end()) {
        return PARTS_OF_SPEECH::UNKNOWN;
    }

    return it->second.type;
}
