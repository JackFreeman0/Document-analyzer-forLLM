#ifndef LEXICON_HPP
#define LEXICON_HPP

#include <string>
#include <unordered_map>

enum class PARTS_OF_SPEECH {
    UNKNOWN,
    ADJECTIVE,
    ADVERB,
    ARTICLE,
    CONJUNCTION,
    DETERMINER,
    INTERJECTION,
    LETTER,
    NAME,
    NOT,
    NOUN,
    NUMBER,
    PREPOSITION,
    PRONOUN,
    VERB
};

class Lexicon {
private:
    struct WordInfo {
        bool isStop;
        PARTS_OF_SPEECH type;
    };

    std::unordered_map<std::string, WordInfo> words;

    static std::string normalizeWord(const std::string& word);
    static PARTS_OF_SPEECH parsePartOfSpeech(const std::string& value);

    Lexicon();
    ~Lexicon();
    Lexicon(const Lexicon&) = delete;
    Lexicon& operator=(const Lexicon&) = delete;
    Lexicon(Lexicon&&) = delete;
    Lexicon& operator=(Lexicon&&) = delete;

public:
    static Lexicon& getInstance();

    int loadcsv(std::string filename);
    bool addWord(std::string word, bool isstop, PARTS_OF_SPEECH wordtype);
    bool isStopWord(std::string word) const;
    PARTS_OF_SPEECH gettype(std::string word) const;
};

#endif
