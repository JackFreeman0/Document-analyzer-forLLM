#ifndef SYLLABIZER_HPP
#define SYLLABIZER_HPP

#include <string>
#include <vector>

class Syllabizer {
public:
    static const std::string vowels;
    static const std::string consonants;
    static const std::string prefixes[];
    static const std::string suffixes[];

    /*! @brief Break a word into syllable start positions.
     *  @param word The word to syllabize.
     *  @return A vector of zero-based syllable starting indexes.
     */
    static std::vector<int> syllabize(std::string word);

private:
    static bool isvowel(char c);
    static bool isconsonant(char c);
    static std::string clean(const std::string& input);
    static std::string getvcpattern(const std::string& input);
};

#endif
