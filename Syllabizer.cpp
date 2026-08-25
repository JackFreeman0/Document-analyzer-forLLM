#include "Syllabizer.hpp"

#include <algorithm>
#include <cctype>
#include <set>

const std::string Syllabizer::vowels = "aeiouyAEIOUY";
const std::string Syllabizer::consonants = "bcdfghjklmnpqrstvwxzBCDFGHJKLMNPQRSTVWXZ";
const std::string Syllabizer::prefixes[] = {"re", "un", "pre", "dis", "non", "de", "con", "en"};
const std::string Syllabizer::suffixes[] = {"ing", "er", "less", "ly", "go", "ment", "tion", "sion", "able", "ous"};

bool Syllabizer::isvowel(char c) {
    return vowels.find(c) < vowels.npos;
}

bool Syllabizer::isconsonant(char c) {
    return consonants.find(c) < consonants.npos;
}

std::string Syllabizer::clean(const std::string& input) {
    std::string cleaned;
    cleaned.reserve(input.size());

    for (unsigned char ch : input) {
        if (ch > 127 || !std::isalpha(ch)) {
            continue;
        }
        cleaned.push_back(static_cast<char>(std::tolower(ch)));
    }

    return cleaned;
}

std::string Syllabizer::getvcpattern(const std::string& input) {
    std::string pattern;

    for (int index = 0; index < static_cast<int>(input.length()); index++) {
        if (input[index] == 'y') {
            pattern.append("V");
        } else if (isvowel(input[index])) {
            if (index < static_cast<int>(input.length()) - 1 && isvowel(input[index + 1])) {
                pattern.append("V");
                index++;
            }
            pattern.append("v");
        } else if (isconsonant(input[index])) {
            pattern.append("c");
        } else {
            return std::string("");
        }
    }

    if (!pattern.empty() && pattern[input.length() - 1] == 'v') {
        pattern[input.length() - 1] = 'V';
    }

    if (!input.empty() && input[input.size() - 1] == 'e') {
        pattern[input.size() - 1] = 'o';
        int index = static_cast<int>(input.size()) - 1;
        while (--index >= 0) {
            if (pattern[index] == 'v') {
                pattern[index] = 'V';
                break;
            }
        }
    }

    return pattern;
}

std::vector<int> Syllabizer::syllabize(std::string word) {
    std::string input = clean(word);
    std::set<int> result;
    result.insert(0);

    std::string vcpattern = getvcpattern(input);
    if (vcpattern.empty()) {
        return std::vector<int>();
    }

    int loc;
    int startloc;
    int endloc;
    bool changed = false;
    bool ruleenable[] = {true, true, true, true, true};

    auto sortedbreaks = [&result]() {
        return std::vector<int>(result.begin(), result.end());
    };

    auto segments = [&]() {
        std::vector<int> breaks = sortedbreaks();
        std::vector<std::pair<int, int>> parts;
        parts.reserve(breaks.size());
        for (int i = 0; i < static_cast<int>(breaks.size()); i++) {
            int left = breaks[i];
            int right = (i + 1 < static_cast<int>(breaks.size())) ? breaks[i + 1] : static_cast<int>(input.size());
            parts.push_back({left, right});
        }
        return parts;
    };

    if (ruleenable[0]) {
        do {
            changed = false;
            for (const auto& segment : segments()) {
                startloc = segment.first;
                endloc = segment.second;
                int seglen = endloc - startloc;

                for (const std::string& prefix : prefixes) {
                    int prefixsize = static_cast<int>(prefix.size());
                    if (prefixsize < seglen &&
                        input.find(prefix, static_cast<std::string::size_type>(startloc)) ==
                            static_cast<std::string::size_type>(startloc)) {
                        if (result.insert(startloc + prefixsize).second) {
                            changed = true;
                        }
                    }
                }

                for (const std::string& suffix : suffixes) {
                    int suffixsize = static_cast<int>(suffix.size());
                    if (suffixsize < seglen && input.compare(endloc - suffixsize, suffixsize, suffix) == 0) {
                        if (result.insert(endloc - suffixsize).second) {
                            changed = true;
                        }
                    }
                }
            }
        } while (changed);
    }

    if (ruleenable[4] && !input.empty()) {
        if ((input[0] == 'o') || (input[0] == 'e')) {
            std::string restofword = vcpattern.substr(1);
            if (restofword.find_first_of("vV") != restofword.npos) {
                result.insert(1);
            }
        }
    }

    if (ruleenable[1] && !result.empty()) {
        for (std::set<int>::iterator iter = result.begin(); iter != result.end();) {
            startloc = *iter;
            endloc = (++iter != result.end()) ? *iter : static_cast<int>(vcpattern.size());
            std::string subpattern = vcpattern.substr(startloc, endloc - startloc);
            std::transform(subpattern.begin(), subpattern.end(), subpattern.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            loc = static_cast<int>(subpattern.find("vccv"));
            while (loc >= 0) {
                result.insert(startloc + loc + 2);
                loc = static_cast<int>(subpattern.find("vccv", loc + 4));
            }
        }
    }

    if (ruleenable[2]) {
        for (const auto& segment : segments()) {
            startloc = segment.first;
            endloc = segment.second;
            if (endloc - startloc > 3 &&
                isvowel(input[startloc]) &&
                isconsonant(input[startloc + 1]) &&
                isvowel(input[startloc + 2])) {
                result.insert(startloc + 1);
            }

            std::string subpattern = vcpattern.substr(startloc, endloc - startloc);
            loc = static_cast<int>(subpattern.find("Vcv"));
            while (loc >= 0) {
                result.insert(startloc + loc + 1);
                loc = static_cast<int>(subpattern.find("Vcv", loc + 3));
            }
        }
    }

    if (ruleenable[3]) {
        for (const auto& segment : segments()) {
            startloc = segment.first;
            endloc = segment.second;
            std::string subpattern = vcpattern.substr(startloc, endloc - startloc);
            std::transform(subpattern.begin(), subpattern.end(), subpattern.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            loc = static_cast<int>(subpattern.find("vcv"));
            while (loc >= 0) {
                result.insert(startloc + loc + 2);
                loc = static_cast<int>(subpattern.find("vcv", loc + 3));
            }
        }
    }

    std::vector<int> retval;
    retval.reserve(result.size());
    for (int value : result) {
        retval.push_back(value);
    }
    return retval;
}
