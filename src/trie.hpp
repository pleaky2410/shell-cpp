#ifndef TRIE_HPP
#define TRIE_HPP

#include <vector>
#include<string_view>

#define SIZE_CHAR 128


struct TrieNode {
    bool is_terminal = false;
    TrieNode* children[SIZE_CHAR] = {};
};

class Trie {
public:
    Trie() : root(new TrieNode{}) {}
    ~Trie() { destroy(root); }

    void insert(std::string_view word);
    bool contains(std::string_view word) const;
    void autocomplete(std::string_view prefix,
                      std::vector<std::string>& out) const;

private:
    TrieNode* root;

    void destroy(TrieNode* node);
};

// class TrieNode {
//     private:
//         int num_active_children; 
//         TrieNode* parent;
//         TrieNode* children[INIT_TRIE_NODE_CHILDREN];
//         std::vector<TrieNode*>* extra_children; // should a trie node have more than INIT_TRIE_NODE_CHILDREN, this acts as a linked list
    
//         public:
//             char letter;
//             TrieNode(char letter, TrieNode* parent, TrieNode* child);
//             ~TrieNode();

//             void add_child(TrieNode* child);
//             void remove_children(TrieNode* child);
// };

#endif