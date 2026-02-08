#include "trie.hpp"
#include <string>
#include <iostream>

// TrieNode::TrieNode(char letter, TrieNode* parent, TrieNode* child) {
//     this->parent = parent;
//     this->letter = letter;
//     if (child != nullptr) {
//         this->num_active_children = 1;
//         this->children[0] = child;
//     } else
//         this->num_active_children = 0;
// }

// TrieNode::~TrieNode() {
//     if (this->num_active_children) {
//         for (int i = 0; i < this->num_active_children and i < MAX_TRIE_NODE_CHILDREN ; i++) {
//             delete this->children[i];
//         }

//         if (this->num_active_children > MAX_TRIE_NODE_CHILDREN) {
//             // go to the back of the queue
//             for (TrieNode* i : *(this->extra_children)) {
//                 delete i;
//             }

//             delete this->extra_children;
//         }
//     }
// }

// void TrieNode::add_child(TrieNode* child) {
//     if (this->num_active_children < MAX_TRIE_NODE_CHILDREN) {
//         this->children[this->num_active_children++] = child;
//         return;
//     } 

//     if (this->num_active_children == MAX_TRIE_NODE_CHILDREN) {
//         this->extra_children = new std::vector<TrieNode*>{child};
//         this->num_active_children++;
//     } else {
//         this->extra_children->push_back(child);
//     }
// }

// void TrieNode::remove_children(TrieNode* child) {
//     for (int i = 0; i < this->num_active_children and i < MAX_TRIE_NODE_CHILDREN; i++) {

//     }
// }

void Trie::destroy(TrieNode* node) {
    int i = 0;
    TrieNode* curr = node->children[0];
    while (curr != nullptr and i < SIZE_CHAR)
    {
        destroy(curr);
        curr = node->children[i++];
    }
    delete node;
}


void Trie::insert(std::string_view word) {
    TrieNode* curr = this->root;
    for (char c : word) {
        if (!curr->children[c]) {
            curr->children[c] = new TrieNode{};
        }
        curr = curr->children[c];
    }
    curr->is_terminal = true;
}


bool Trie::contains(std::string_view word) const {
    TrieNode* curr = this->root;
    for (char c: word) {
        if (!curr->children[c]) return false;
        curr = curr->children[c];
    }
    return curr->is_terminal;
}

void inline autocomplete_helper(std::string& curr, TrieNode* node, std::vector<std::string>& out) {
    if (!node) return;
    if (node->is_terminal)  out.push_back(std::string(curr));

    for (int i = 0; i < 128; i++) {
        if (!node->children[i]) continue;
        std::string curr_cp(curr);
        curr_cp.push_back((char) i);
        autocomplete_helper(curr_cp, node->children[i], out);
    }
}

void Trie::autocomplete(std::string_view prefix, std::vector<std::string>& out) const {
    // std::cerr << "autcomplete prefix: " << prefix << "|\n";
    TrieNode* curr = this->root;

    // check that this prefix has any matches at all
    for (char c: prefix) {
        if (!curr->children[c]) return;
        curr = curr->children[c];
    }

    // we are now at the full prefix, from here we check what words are stored in the trie
    std::string prefix_str(prefix);

    for (int i = 0; i < SIZE_CHAR; i++) {
        std::string p(prefix_str + (char) i);
        // std::string p(prefix_str);
        // p.push_back((char) i);
        autocomplete_helper(p, curr->children[i], out);
    }
}
