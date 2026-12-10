#ifndef TEXT_ALGORITHMS_H
#define TEXT_ALGORITHMS_H

#include "incident_desk.h"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

// Chapter 11: dynamic programming (longest common subsequence) and a greedy algorithm
// (Huffman coding). Both work on incident text.

// Length of the longest common subsequence of a and b, using a tabulation table.
// O(m * n) time and space for strings of length m and n.
int longestCommonSubsequence(const std::string& a, const std::string& b);

// 2 * LCS / (length of a + length of b), ignoring letter case. 1.0 means identical text.
double titleSimilarity(const std::string& a, const std::string& b);

// Huffman coding: frequent characters get short bit codes, rare ones get long codes.
// The tree is built greedily with our min-heap, always merging the two least frequent subtrees.
class HuffmanCode {
public:
    struct Symbol {
        char symbol;
        std::size_t count;
        std::string code;
    };

    // Builds the tree from the character counts in text. O(n + k log k) for n characters and
    // k distinct characters.
    explicit HuffmanCode(const std::string& text);

    std::string encode(const std::string& text) const;  // Bits as '0' and '1' characters. O(total bits).
    std::string decode(const std::string& bits) const;  // Walks the tree from the root for each code.
    std::size_t symbolCount() const { return symbols_.size(); }
    // Every symbol with its count and code, most frequent first.
    const std::vector<Symbol>& symbols() const { return symbols_; }

private:
    // The tree is stored in a vector. Children are vector positions, and -1 means none.
    // Leaves hold a symbol; internal nodes hold the combined count of their subtree.
    struct Node {
        std::size_t count;
        char symbol;
        int left = -1;
        int right = -1;
    };

    std::vector<Node> nodes_;
    int root_ = -1;
    std::array<std::string, 256> codes_;
    std::vector<Symbol> symbols_;

    void assignCodes(int node, const std::string& prefix);  // Recursive: left adds '0', right adds '1'.
};

// ---------- Uses on the incident desk ----------

struct SimilarIncident {
    const Incident* incident;
    double similarity;
};

// Active incidents whose titles are at least `threshold` similar to `title`, most similar first.
// Used to warn about duplicate reports. O(a * m * n) for a active incidents.
std::vector<SimilarIncident> similarActiveIncidents(const IncidentDesk& desk, const std::string& title,
                                                    double threshold = 0.75);

struct ArchiveReport {
    std::size_t characters = 0;
    std::size_t distinctSymbols = 0;
    std::size_t fixedBits = 0;    // 8 bits per character
    std::size_t huffmanBits = 0;
    bool roundTrip = false;       // Decoding the bits gave back the original text exactly.
    std::vector<HuffmanCode::Symbol> commonSymbols;  // Up to five most frequent
};

// Huffman-encodes the text of every incident (title, device, and note, in ID order), as an
// archive of the case file would, then decodes it to confirm nothing was lost.
ArchiveReport archiveReport(const IncidentDesk& desk);

#endif
