#include "text_algorithms.h"

#include "algorithms.h"
#include "network_map.h"

#include <algorithm>
#include <cctype>
#include <limits>
#include <stdexcept>

int longestCommonSubsequence(const std::string& a, const std::string& b) {
    // table[i][j] = LCS length of the first i characters of a and the first j characters of b.
    // Row 0 and column 0 stay 0 because an empty string shares nothing.
    std::vector<std::vector<int>> table(a.size() + 1, std::vector<int>(b.size() + 1, 0));
    for (std::size_t i = 1; i <= a.size(); ++i) {
        for (std::size_t j = 1; j <= b.size(); ++j) {
            if (a[i - 1] == b[j - 1]) {
                table[i][j] = table[i - 1][j - 1] + 1;  // Matching characters extend the shorter answer.
            } else {
                table[i][j] = std::max(table[i - 1][j], table[i][j - 1]);  // Drop one character.
            }
        }
    }
    return table[a.size()][b.size()];
}

double titleSimilarity(const std::string& a, const std::string& b) {
    if (a.empty() && b.empty()) {
        return 1.0;
    }
    auto lower = [](std::string text) {
        for (char& letter : text) {
            letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
        }
        return text;
    };
    const int common = longestCommonSubsequence(lower(a), lower(b));
    return 2.0 * common / static_cast<double>(a.size() + b.size());
}

HuffmanCode::HuffmanCode(const std::string& text) {
    // 1. Count each character.
    std::array<std::size_t, 256> counts{};
    for (char letter : text) {
        ++counts[static_cast<unsigned char>(letter)];
    }
    if (text.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        throw std::length_error("Text is too long to encode.");
    }

    // 2. One leaf per character that appears, all placed in the min-heap by count.
    MinHeap heap;
    for (int value = 0; value < 256; ++value) {
        if (counts[value] > 0) {
            nodes_.push_back({counts[value], static_cast<char>(value)});
            heap.push({static_cast<int>(counts[value]), static_cast<int>(nodes_.size()) - 1});
        }
    }
    if (nodes_.empty()) {
        return;
    }

    // 3. Greedy step: repeatedly join the two least frequent subtrees under a new parent.
    while (heap.size() > 1) {
        const MinHeap::Item first = heap.pop();
        const MinHeap::Item second = heap.pop();
        Node parent{nodes_[first.id].count + nodes_[second.id].count, '\0', first.id, second.id};
        nodes_.push_back(parent);
        heap.push({static_cast<int>(parent.count), static_cast<int>(nodes_.size()) - 1});
    }
    root_ = heap.pop().id;

    // 4. Read each code off the tree. A tree with one leaf still needs a 1-bit code.
    if (nodes_[root_].left < 0) {
        codes_[static_cast<unsigned char>(nodes_[root_].symbol)] = "0";
    } else {
        assignCodes(root_, "");
    }

    for (int value = 0; value < 256; ++value) {
        if (counts[value] > 0) {
            symbols_.push_back({static_cast<char>(value), counts[value], codes_[value]});
        }
    }
    mergeSort(symbols_, [](const Symbol& first, const Symbol& second) { return first.count > second.count; });
}

void HuffmanCode::assignCodes(int node, const std::string& prefix) {
    if (nodes_[node].left < 0) {
        codes_[static_cast<unsigned char>(nodes_[node].symbol)] = prefix;
        return;
    }
    assignCodes(nodes_[node].left, prefix + "0");
    assignCodes(nodes_[node].right, prefix + "1");
}

std::string HuffmanCode::encode(const std::string& text) const {
    std::string bits;
    for (char letter : text) {
        const std::string& code = codes_[static_cast<unsigned char>(letter)];
        if (code.empty()) {
            throw std::invalid_argument("Character was not in the text used to build the code.");
        }
        bits += code;
    }
    return bits;
}

std::string HuffmanCode::decode(const std::string& bits) const {
    std::string text;
    if (root_ < 0) {
        return text;
    }
    if (nodes_[root_].left < 0) {  // One symbol: every bit is that symbol.
        return std::string(bits.size(), nodes_[root_].symbol);
    }
    // Prefix-free codes mean we can walk down from the root and emit a symbol at each leaf.
    int node = root_;
    for (char bit : bits) {
        node = bit == '0' ? nodes_[node].left : nodes_[node].right;
        if (nodes_[node].left < 0) {
            text += nodes_[node].symbol;
            node = root_;
        }
    }
    return text;
}

std::vector<SimilarIncident> similarActiveIncidents(const IncidentDesk& desk, const std::string& title,
                                                    double threshold) {
    std::vector<SimilarIncident> similar;
    for (const Incident* incident : desk.activeRecords()) {
        const double score = titleSimilarity(title, incident->title);
        if (score >= threshold) {
            similar.push_back({incident, score});
        }
    }
    mergeSort(similar, [](const SimilarIncident& first, const SimilarIncident& second) {
        return first.similarity > second.similarity;
    });
    return similar;
}

ArchiveReport archiveReport(const IncidentDesk& desk) {
    std::string text;
    for (const Incident* incident : desk.filterRecords()) {
        text += incident->title + '\n' + incident->device + '\n' + incident->description + '\n';
    }
    ArchiveReport report;
    report.characters = text.size();
    report.fixedBits = 8 * text.size();
    if (text.empty()) {
        report.roundTrip = true;
        return report;
    }
    const HuffmanCode code(text);
    const std::string bits = code.encode(text);
    report.distinctSymbols = code.symbolCount();
    report.huffmanBits = bits.size();
    report.roundTrip = code.decode(bits) == text;
    for (std::size_t index = 0; index < code.symbols().size() && index < 5; ++index) {
        report.commonSymbols.push_back(code.symbols()[index]);
    }
    return report;
}
