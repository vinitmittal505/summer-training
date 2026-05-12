#include <iostream>
#include <fstream>
#include <queue>
#include <unordered_map>
#include <vector>
using namespace std;

struct Node {
    char ch;
    int freq;
    Node *left, *right;
    Node(char c, int f) : ch(c), freq(f), left(NULL), right(NULL) {}
};

// Comparator for min-heap
struct Compare {
    bool operator()(Node* a, Node* b) {
        return a->freq > b->freq;
    }
};

// Generate Huffman Codes
void buildCodes(Node* root, string str, unordered_map<char, string> &huffmanCode) {
    if (!root)
        return;
    if (!root->left && !root->right) {
        huffmanCode[root->ch] = str;
    }
    buildCodes(root->left, str + "0", huffmanCode);
    buildCodes(root->right, str + "1", huffmanCode);
}

// Build Huffman Tree
Node* buildHuffmanTree(unordered_map<char, int> &freqMap) {
    priority_queue<Node*, vector<Node*>, Compare> pq;
    for (auto pair : freqMap) {
        pq.push(new Node(pair.first, pair.second));
    }

    while (pq.size() != 1) {
        Node *left = pq.top(); pq.pop();
        Node *right = pq.top(); pq.pop();
        Node *sum = new Node('\0', left->freq + right->freq);
        sum->left = left;
        sum->right = right;
        pq.push(sum);
    }
    return pq.top();
}

// Compress and write to binary file
void compress(string inputFile, string outputFile) {
    ifstream in(inputFile, ios::binary);
    string text((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());

    unordered_map<char, int> freqMap;
    for (char ch : text)
        freqMap[ch]++;

    Node* root = buildHuffmanTree(freqMap);

    unordered_map<char, string> huffmanCode;
    buildCodes(root, "", huffmanCode);

    string encoded = "";
    for (char ch : text)
        encoded += huffmanCode[ch];

    // Save frequency table (needed for decompression)
    ofstream out(outputFile, ios::binary);
    int tableSize = freqMap.size();
    out.write((char*)&tableSize, sizeof(int));
    for (auto pair : freqMap) {
        out.write((char*)&pair.first, sizeof(char));
        out.write((char*)&pair.second, sizeof(int));
    }

    // Write encoded bits
    int byte = 0, bitCount = 0;
    for (char bit : encoded) {
        byte = byte << 1 | (bit - '0');
        bitCount++;
        if (bitCount == 8) {
            out.put(byte);
            byte = 0;
            bitCount = 0;
        }
    }
    if (bitCount > 0) {
        byte <<= (8 - bitCount);
        out.put(byte);
    }

    in.close();
    out.close();
    cout << "Compression complete.\n";
}

// Decompress file
void decompress(string compressedFile, string outputFile) {
    ifstream in(compressedFile, ios::binary);

    int tableSize;
    in.read((char*)&tableSize, sizeof(int));
    unordered_map<char, int> freqMap;
    for (int i = 0; i < tableSize; ++i) {
        char ch;
        int freq;
        in.read((char*)&ch, sizeof(char));
        in.read((char*)&freq, sizeof(int));
        freqMap[ch] = freq;
    }

    Node* root = buildHuffmanTree(freqMap);

    // Read encoded bits
    string encoded = "";
    char byte;
    while (in.get(byte)) {
        for (int i = 7; i >= 0; --i)
            encoded += ((byte >> i) & 1) ? '1' : '0';
    }

    ofstream out(outputFile);
    Node* curr = root;
    for (char bit : encoded) {
        curr = (bit == '0') ? curr->left : curr->right;
        if (!curr->left && !curr->right) {
            out.put(curr->ch);
            curr = root;
        }
    }

    in.close();
    out.close();
    cout << "Decompression complete.\n";
}

// Main
int main() {
    string inputFile = "input.txt";
    string compressedFile = "compressed.bin";
    string outputFile = "output.txt";

    compress(inputFile, compressedFile);
    decompress(compressedFile, outputFile);

    return 0;
}

