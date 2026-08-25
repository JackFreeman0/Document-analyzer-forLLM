// Document.hpp   Jack Freeman  VT     ECE 3574  Jan 27 2026
// Edited for milestone 4, 3/16
//  header file for the Document class

#ifndef DOCUMENT_HPP
#define DOCUMENT_HPP


#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include "Lexicon.hpp"
#include "Token.hpp"
#include "Syllabizer.hpp"

class Document {
private:
    std::string filename;         
    std::string contents;        
    std::vector<Token> tokens;    
    std::vector<int> tokenPositions;
    std::unordered_map<int, std::unordered_map<std::string, int>> tupleCounts;
    std::unordered_map<int, std::vector<std::pair<std::string,int>>> tupleRanks;
    mutable std::string html;
    mutable std::string syllabized;
    Lexicon* plexicon;

static std::string normalizeText(const std::string& s);


    void tokenize();            
    void buildHTMLCache() const;
    void buildSyllabizedCache() const;

public:
    /*! @brief Construct an empty document. */
    Document();    

    /*! @brief Construct a document from a text string.
     *  @param s The text to normalize and tokenize.
     */
    Document(const std::string& s);

    /*! @brief Copy-construct a document from another document.
     *  @param other The document to copy.
     */
    Document(const Document& other);

    /*! @brief Assign this document from another document.
     *  @param rhs The document to copy from.
     *  @return A reference to this document after assignment.
     */
    Document& operator=(const Document& rhs);

    /*! @brief Compare two documents for equality.
     *  @param rhs The document to compare against.
     *  @return True when the documents contain the same stored state.
     */
    bool operator==(const Document& rhs) const;

    /*! @brief Load a document from disk.
     *  @param filename_in Path to the file to read.
     *  @return The number of characters loaded, or -1 on failure.
     */
    int load(std::string filename_in);
    int loadContents(std::string filename_in);
    void analyze();
    void buildHTML();
    void extracttokens(int numthreads);

    /*! @brief Get the number of word tokens in the document.
     *  @return The token count.
     */
    int numtokens() const;
    int numuniquewords() const;

    /*! @brief Get the file name or path most recently loaded.
     *  @return The stored file name string.
     */
    std::string getFilename() const {
         return filename; 
        }

    /*! @brief Get the normalized document contents.
     *  @return The document text after normalization.
     */
    std::string getContents() const { 
        return contents; 
    }

    /*! @brief Get the token list for the document.
     *  @return A const reference to the document tokens.
     */
    const std::vector<Token>& getTokens() const { 
        return tokens; 
    }

    /*! @brief Compute tuple counts for a specific tuple length.
     *  @param len The tuple length to count.
     *  @return The number of distinct tuples of that length.
     */
    int computecounts(int len);

    /*! @brief Get a ranked tuple and its count for a tuple length.
     *  @param len The tuple length previously counted.
     *  @param num The zero-based rank to retrieve.
     *  @param tuple Output parameter that receives the tuple text.
     *  @param count Output parameter that receives the tuple count.
     *  @return The requested rank, or a negative error code.
     */
    int gettuplecount(int len, int num, std::string& tuple, int& count);

    /*! @brief Count the total number of syllables in the document.
     *  @return The syllable count across all tokens.
     */
    int numsyllables() const;

    /*! @brief Count the number of sentences in the document.
     *  @return The sentence count inferred from punctuation.
     */
    int numsentences() const;

    /*! @brief Count the number of hard words in the document.
     *  @return The number of tokens with more than two syllables.
     */
    int numhardwords() const;

    void setlexinfo(Lexicon* lexicon);
    std::string getHTML() const;
    std::string& gethtmlcontent() const;
    std::string& gethtmlcontents() const;
    std::string& getsyllabizedcontents() const;

    /*! @brief Compute the Flesch reading ease score.
     *  @return The reading ease score, or -1 if it cannot be computed.
     */
    double getreadingease() const;

    /*! @brief Compute the Flesch-Kincaid grade level.
     *  @return The Flesch-Kincaid grade level, or -1 if it cannot be computed.
     */
    double getfkgradelevel() const;

    /*! @brief Compute the Gunning-Fog grade level.
     *  @return The Gunning-Fog grade level, or -1 if it cannot be computed.
     */
    double getgfgradelevel() const;
};

#endif
