// Document.cpp  Jack Freeman  VT     ECE 3574  Jan 27 2026
//  implementation file for the Document class
// edited for milestone 4, 3/16

#include "Document.hpp"

#include <fstream>
#include <sstream>
#include <cctype>
#include <algorithm>
#include <thread>
#include <vector>

#include "ThreadSafeQueue.hpp"

namespace {

std::string escapeHtmlChar(char ch) {
    switch (ch) {
        case '&':
            return "&amp;";
        case '<':
            return "&lt;";
        case '>':
            return "&gt;";
        default:
            return std::string(1, ch);
    }
}

std::string syllabizedWord(const Token& token) {
    const std::string word = token.get();
    const std::vector<int> breaks = token.getsyllablebreaks();
    std::string result;
    result.reserve(word.size() + breaks.size());

    size_t breakIndex = 0;
    for (int i = 0; i < static_cast<int>(word.size()); ++i) {
        while (breakIndex < breaks.size() && breaks[breakIndex] < i) {
            ++breakIndex;
        }

        if (i > 0 && breakIndex < breaks.size() && breaks[breakIndex] == i) {
            result.push_back('-');
        }

        result.push_back(word[static_cast<size_t>(i)]);
    }

    return result;
}

std::pair<Token, int> processTokenWorkItem(std::pair<Token, int> item, const Lexicon* lexicon) {
    item.first.setsyllablebreaks(Syllabizer::syllabize(item.first.get()));
    item.first.setlexinfo(lexicon);
    return item;
}

}  // namespace


std::string Document::normalizeText(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (unsigned char ch : s) {
        if (ch > 127) continue; 
        out.push_back(static_cast<char>(std::tolower(ch)));
    }
    return out;
}



Document::Document()
    : filename(""),
      contents(""),
      tokens(),
      tokenPositions(),
      html(""),
      syllabized(""),
      plexicon(&Lexicon::getInstance()) {}

Document::Document(const std::string& s)
    : filename(""),
      contents(normalizeText(s)),
      tokens(),
      tokenPositions(),
      html(""),
      syllabized(""),
      plexicon(&Lexicon::getInstance()) {
    extracttokens(1);
}

Document::Document(const Document& other)
    : filename(other.filename),
      contents(other.contents),
      tokens(other.tokens),
      tokenPositions(other.tokenPositions),
      tupleCounts(other.tupleCounts),
      tupleRanks(other.tupleRanks),
      html(other.html),
      syllabized(other.syllabized),
      plexicon(other.plexicon) {}

Document& Document::operator=(const Document& rhs) {
    if (this != &rhs) {
        filename = rhs.filename;
        contents = rhs.contents;
        tokens = rhs.tokens;
        tokenPositions = rhs.tokenPositions;
        tupleCounts = rhs.tupleCounts;
        tupleRanks = rhs.tupleRanks;
        html = rhs.html;
        syllabized = rhs.syllabized;
        plexicon = rhs.plexicon;
    }
    return *this;
}

bool Document::operator==(const Document& rhs) const {
    return filename == rhs.filename
        && contents == rhs.contents
        && tokens == rhs.tokens
        && tokenPositions == rhs.tokenPositions
        && tupleCounts == rhs.tupleCounts
        && tupleRanks == rhs.tupleRanks
        && html == rhs.html
        && syllabized == rhs.syllabized;
}

int Document::load(std::string filename_in) {
    const int loadResult = loadContents(filename_in);
    if (loadResult < 0) {
        return loadResult;
    }

    analyze();
    buildHTML();

    return loadResult;
}

int Document::loadContents(std::string filename_in) {
    std::ifstream fin(filename_in, std::ios::in | std::ios::binary);
    if (!fin.is_open()) {
        return -1; 
    }

    std::ostringstream ss;
    ss << fin.rdbuf();
    std::string tempContents = ss.str();
    fin.close();

    filename = filename_in;
    contents = normalizeText(tempContents);

    extracttokens(1);

    tupleCounts.clear();
    tupleRanks.clear();
    html.clear();
    syllabized.clear();

    return static_cast<int>(contents.size());
}

void Document::analyze() {
    tupleCounts.clear();
    tupleRanks.clear();

    if (plexicon != nullptr) {
        setlexinfo(plexicon);
    }
}

void Document::buildHTMLCache() const {
    html = "<html><body><div style=\"white-space:pre-wrap;\">";
    size_t pos = 0;

    for (size_t tokenIndex = 0; tokenIndex < tokens.size(); ++tokenIndex) {
        const size_t start = static_cast<size_t>(tokenPositions[tokenIndex]);
        while (pos < start && pos < contents.size()) {
            html += escapeHtmlChar(contents[pos]);
            ++pos;
        }

        html += tokens[tokenIndex].getHTML();
        pos = start + tokens[tokenIndex].get().size();
    }

    while (pos < contents.size()) {
        html += escapeHtmlChar(contents[pos]);
        ++pos;
    }

    html += "</div></body></html>";
}

void Document::buildSyllabizedCache() const {
    syllabized.clear();
    syllabized.reserve(contents.size() + tokens.size());

    size_t pos = 0;
    for (size_t tokenIndex = 0; tokenIndex < tokens.size(); ++tokenIndex) {
        const size_t start = static_cast<size_t>(tokenPositions[tokenIndex]);
        if (pos < start && start <= contents.size()) {
            syllabized += contents.substr(pos, start - pos);
        }

        syllabized += syllabizedWord(tokens[tokenIndex]);
        pos = start + tokens[tokenIndex].get().size();
    }

    if (pos < contents.size()) {
        syllabized += contents.substr(pos);
    }
}

void Document::buildHTML() {
    buildHTMLCache();
}

int Document::numtokens() const {
    return static_cast<int>(tokens.size());
}

int Document::numuniquewords() const {
    std::unordered_set<std::string> uniqueWords;
    uniqueWords.reserve(tokens.size());

    for (const Token& token : tokens) {
        uniqueWords.insert(token.get());
    }

    return static_cast<int>(uniqueWords.size());
}

void Document::tokenize() {
    extracttokens(1);
}

void Document::extracttokens(int numthreads) {
    tokens.clear();
    tokenPositions.clear();
    html.clear();
    syllabized.clear();

    const int threadCount = std::max(1, numthreads);

    using TokenWorkItem = std::pair<Token, int>;
    ThreadSafeQueue<TokenWorkItem> workQueue;
    ThreadSafeQueue<TokenWorkItem> resultQueue;

    const Lexicon* lexicon = plexicon;
    if (lexicon == nullptr) {
        lexicon = &Lexicon::getInstance();
    }

    std::vector<std::thread> workers;
    workers.reserve(static_cast<size_t>(threadCount));
    for (int i = 0; i < threadCount; ++i) {
        workers.emplace_back([&workQueue, &resultQueue, lexicon]() {
            while (true) {
                TokenWorkItem item = workQueue.pop();
                if (item.first.get().empty()) {
                    break;
                }

                resultQueue.push(processTokenWorkItem(std::move(item), lexicon));
            }
        });
    }

    std::string cur;
    enum class Mode { NONE, WORD, NUMBER };
    Mode mode = Mode::NONE;
    int tokenStart = -1;
    int produced = 0;

    auto flush = [&]() {
        if (!cur.empty()) {
            workQueue.push({Token(cur), tokenStart});
            cur.clear();
            tokenStart = -1;
            ++produced;
        }
        mode = Mode::NONE;
    };

    auto isSeparatorPunct = [&](unsigned char ch) -> bool {
        switch (ch) {
            case ' ':
            case '\t': 
            case '\n': 
            case '\r':
            case '"': 
            case '\'':
            case ',':
            case '.': 
            case '?': 
            case '!':
            case '-': 
            case ';': 
            case ':':
            case '#': 
            case '$': 
            case '&':
            case '(': 
            case ')': 
            case '*':
                return true;
            default:
                return false;
        }
    };

    for (size_t i = 0; i < contents.size(); i++) {
        unsigned char ch = static_cast<unsigned char>(contents[i]);

        if (isSeparatorPunct(ch)) {
            flush();
            continue;
        }

        if (std::isdigit(ch)) {
            flush();
            continue;
        }

        if (std::isalpha(ch)) {
            if (mode != Mode::WORD) {
                flush();
                mode = Mode::WORD;
                tokenStart = static_cast<int>(i);
            }
            cur.push_back(static_cast<char>(ch));
        } else {
            flush();
        }
    }

    flush();

    for (int i = 0; i < threadCount; ++i) {
        workQueue.push({Token(""), -1});
    }

    std::vector<TokenWorkItem> results;
    results.reserve(static_cast<size_t>(produced));
    for (int i = 0; i < produced; ++i) {
        results.push_back(resultQueue.pop());
    }

    for (std::thread& worker : workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }

    std::sort(results.begin(), results.end(),
        [](const TokenWorkItem& lhs, const TokenWorkItem& rhs) {
            return lhs.second < rhs.second;
        });

    tokens.reserve(results.size());
    tokenPositions.reserve(results.size());
    for (const TokenWorkItem& item : results) {
        tokens.push_back(item.first);
        tokenPositions.push_back(item.second);
    }
}

int Document::computecounts(int len) {
    if (len <= 0) return 0;

    tupleCounts[len].clear();
    tupleRanks.erase(len);

    int n = static_cast<int>(tokens.size());
    if (n < len){
         return 0;
    }

    auto& counts = tupleCounts[len];

    for (int i = 0; i <= n - len; i++) {
        std::string tup = tokens[i].get();
        for (int k = 1; k < len; k++) {
            tup += " ";
            tup += tokens[i + k].get();
        }
        counts[tup] += 1;
    }

    std::vector<std::pair<std::string,int>> ranked;
    ranked.reserve(counts.size());
    for (const auto& kv : counts){
         ranked.push_back(kv);
    }
    std::sort(ranked.begin(), ranked.end(),
        [](const auto& a, const auto& b) {
            if (a.second != b.second){
            return a.second > b.second; 
        }
            return a.first < b.first; 
        });

    tupleRanks[len] = ranked;

    return static_cast<int>(counts.size()); 
}

int Document::gettuplecount(int len, int num, std::string& tuple, int& count) {
    if (tupleRanks.find(len) == tupleRanks.end()){
        return -1; 
    }
    if (num < 0){
        return -2;
    }
    const auto& ranked = tupleRanks[len];
    if (num >= static_cast<int>(ranked.size())){
         return -2;
    }
    tuple = ranked[num].first;
    count = ranked[num].second;
    return num;
}
int Document::numsyllables() const {
    int total = 0;

    for (const Token& t : tokens) {
        total += t.numsyllables();
    }

    return total;
}

int Document::numsentences() const {
    if (contents.empty()) return 0;

    int count = 0;

    for (int i = 0; i < static_cast<int>(contents.size()); i++) {
        char ch = contents[i];

        if (ch == '?'
            || ch == '!') {
            count++;
        }
        else if (ch == '.') {
            bool prevIsDot = (i > 0 && contents[i - 1] == '.');
            bool nextIsDot = (i + 1 < static_cast<int>(contents.size()) && contents[i + 1] == '.');

            if (!prevIsDot && !nextIsDot) {
                count++;
            }
        }
    }

    return count;
}

int Document::numhardwords() const {
    int count = 0;

    for (const Token& t : tokens) {
        if (t.numsyllables() > 2) {
            count++;
        }
    }

    return count;
}

void Document::setlexinfo(Lexicon* lexicon) {
    plexicon = lexicon;
    for (Token& token : tokens) {
        token.setlexinfo(lexicon);
    }
    html.clear();
}

std::string Document::getHTML() const {
    return gethtmlcontents();
}

std::string& Document::gethtmlcontent() const {
    return gethtmlcontents();
}

std::string& Document::gethtmlcontents() const {
    if (html.empty()) {
        buildHTMLCache();
    }

    return html;
}

std::string& Document::getsyllabizedcontents() const {
    if (syllabized.empty()) {
        buildSyllabizedCache();
    }

    return syllabized;
}

double Document::getreadingease() const {
    double words = static_cast<double>(numtokens());
    double sentences = static_cast<double>(numsentences());
    double syllables = static_cast<double>(numsyllables());

    if (words == 0 || sentences == 0){
        return -1;
    }
    return 206.835 - 1.015 * (words / sentences) - 84.6 * (syllables / words);
}

double Document::getfkgradelevel() const {
    double words = static_cast<double>(numtokens());
    double sentences = static_cast<double>(numsentences());
    double syllables = static_cast<double>(numsyllables());

    if (words == 0 || sentences == 0){
        return -1;
    }

    return 0.39 * (words / sentences) + 11.8 * (syllables / words) - 15.59;
}

double Document::getgfgradelevel() const {
    double words = static_cast<double>(numtokens());
    double sentences = static_cast<double>(numsentences());
    double hardwords = static_cast<double>(numhardwords());

    if (words == 0 || sentences == 0){
        return -1;
    }

    return 0.4 * ((words / sentences) + 25.0 * (hardwords / words));
}
