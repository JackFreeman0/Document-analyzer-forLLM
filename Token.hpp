// Token.hpp  Jack Freeman  VT     ECE 3574  Jan 27 2026
// header file for the Token class 
// edited for milestone 2, 2/16

#ifndef TOKEN_HPP
#define TOKEN_HPP

#include <string>
#include <vector>

#include "Lexicon.hpp"
#include "Syllabizer.hpp"

class Token {
private:
    std::string contents;
    std::vector<int> syllableBreaks;
    bool stopWord;
    PARTS_OF_SPEECH wordType;

public:
    /*! @brief Construct an empty token. */
    Token() : contents(""), syllableBreaks(), stopWord(false), wordType(PARTS_OF_SPEECH::UNKNOWN) {}

    /*! @brief Construct a token from a string.
     *  @param s The token text to store.
     */
    Token(const std::string& s)
        : contents(s),
          syllableBreaks(Syllabizer::syllabize(s)),
          stopWord(false),
          wordType(PARTS_OF_SPEECH::UNKNOWN) {}

    /*! @brief Copy-construct a token from another token.
     *  @param other The token to copy.
     */
    Token(const Token& other)
        : contents(other.contents),
          syllableBreaks(other.syllableBreaks),
          stopWord(other.stopWord),
          wordType(other.wordType) {}

    /*! @brief Assign this token from another token.
     *  @param rhs The token to copy from.
     *  @return A reference to this token after assignment.
     */
    Token& operator=(const Token& rhs) {
        if (this != &rhs) {
            contents = rhs.contents;
            syllableBreaks = rhs.syllableBreaks;
            stopWord = rhs.stopWord;
            wordType = rhs.wordType;
        }
        return *this;
    }

    /*! @brief Compare two tokens for equality.
     *  @param rhs The token to compare against.
     *  @return True when the tokens store the same contents.
     */
    bool operator==(const Token& rhs) const {
        return contents == rhs.contents
            && syllableBreaks == rhs.syllableBreaks
            && stopWord == rhs.stopWord
            && wordType == rhs.wordType;
    }

    /*! @brief Get the text stored in the token.
     *  @return The token contents.
     */
    std::string get() const {
        return contents;
    }

    /*! @brief Count the syllables in the token.
     *  @return The number of syllables detected by the syllabizer.
     */
    int numsyllables() const {
        return static_cast<int>(syllableBreaks.size());
    }

    /*! @brief Get the syllable break positions for the token.
     *  @return A vector of starting indexes for each syllable.
     */
    std::vector<int> getsyllablebreaks() const {
        return syllableBreaks;
    }

    void setsyllablebreaks(const std::vector<int>& breaks) {
        syllableBreaks = breaks;
    }

    void setlexinfo(const Lexicon* lexicon) {
        if (lexicon == nullptr) {
            stopWord = false;
            wordType = PARTS_OF_SPEECH::UNKNOWN;
            return;
        }

        stopWord = lexicon->isStopWord(contents);
        wordType = lexicon->gettype(contents);
    }

    void setlexinfo() {
        setlexinfo(&Lexicon::getInstance());
    }

    bool isStopWord() const {
        return stopWord;
    }

    PARTS_OF_SPEECH gettype() const {
        return wordType;
    }

    std::string getHTML() const {
        if (stopWord) {
            return "<span style=\"color:black;\"><i>" + contents + "</i></span>";
        }

        switch (wordType) {
            case PARTS_OF_SPEECH::NOUN:
                return "<span style=\"color:red;\">" + contents + "</span>";
            case PARTS_OF_SPEECH::VERB:
                return "<span style=\"color:green;\">" + contents + "</span>";
            case PARTS_OF_SPEECH::ADJECTIVE:
            case PARTS_OF_SPEECH::ADVERB:
                return "<span style=\"color:blue;\">" + contents + "</span>";
            case PARTS_OF_SPEECH::CONJUNCTION:
                return "<span style=\"color:darkviolet;\">" + contents + "</span>";
            case PARTS_OF_SPEECH::UNKNOWN:
                return contents + "[?]";
            case PARTS_OF_SPEECH::NAME:
                return "<span style=\"color:black;\">" + contents + "</span>";
            default:
                return "<span style=\"color:black;\">" + contents + "</span>";
        }
    }
};

#endif
