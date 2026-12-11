#include <algorithm>
#include <cstddef>
#include <iostream>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>


class SuffixTree {
    static constexpr std::size_t root = 0;

    struct Node {
        std::size_t begin, end;
        std::size_t suffixLink = root;
        std::map<int, std::size_t> children;
        Node(std::size_t begin, std::size_t end) : begin(begin), end(end) {}
    };

    std::size_t separator;
    std::string text;
    std::vector<Node> nodes;

    int symbol(std::size_t position) const {
        if (position == separator) {
            return 256;
        }
        if (position == text.size() - 1) {
            return 257;
        }
        return static_cast<unsigned char>(text[position]);
    }

    std::size_t addNode(std::size_t begin, std::size_t end) {
        nodes.emplace_back(begin, end);
        return nodes.size() - 1;
    }

    void build() {
        addNode(0, 0);
        std::size_t active = root;
        std::size_t edge = 0;
        std::size_t length = 0;
        std::size_t pending = 0;

        for (std::size_t pos = 0; pos < text.size(); ++pos) {
            ++pending;
            std::size_t previousSplit = root;
            while (pending > 0) {
                if (length == 0) {
                    edge = pos;
                }
                const int first = symbol(edge);
                const auto it = nodes[active].children.find(first);
                if (it == nodes[active].children.end()) {
                    const std::size_t leaf = addNode(pos, text.size());
                    nodes[active].children.emplace(first, leaf);
                    if (previousSplit != root) {
                        nodes[previousSplit].suffixLink = active;
                        previousSplit = root;
                    }
                } else {
                    const std::size_t child = it->second;
                    const std::size_t begin = nodes[child].begin;
                    const std::size_t edgeLength = std::min(nodes[child].end, pos + 1) - begin;
                    if (length >= edgeLength) {
                        edge += edgeLength;
                        length -= edgeLength;
                        active = child;
                        continue;
                    }
                    if (symbol(begin + length) == symbol(pos)) {
                        if (previousSplit != root) {
                            nodes[previousSplit].suffixLink = active;
                        }
                        ++length;
                        break;
                    }
                    const std::size_t cut = begin + length;
                    const std::size_t split = addNode(begin, cut);
                    const std::size_t leaf = addNode(pos, text.size());
                    nodes[active].children[first] = split;
                    nodes[child].begin = cut;
                    nodes[split].children.emplace(symbol(cut), child);
                    nodes[split].children.emplace(symbol(pos), leaf);
                    if (previousSplit != root) {
                        nodes[previousSplit].suffixLink = split;
                    }
                    previousSplit = split;
                }

                --pending;
                if (active != root) {
                    active = nodes[active].suffixLink;
                } else if (length > 0) {
                    --length;
                    edge = pos + 1 - pending;
                }
            }
        }
    }

public:
    SuffixTree(std::string first, const std::string& second)
        : separator(first.size()), text(std::move(first)) {
        text.reserve(text.size() + second.size() + 2);
        text.push_back('\0');
        text += second;
        text.push_back('\0');
        build();
    }

    void printLongestCommon() const {
        struct Visit {
            std::size_t node, depth;
        };
        std::vector<Visit> stack{{root, 0}};
        std::vector<Visit> order;
        order.reserve(nodes.size());
        while (!stack.empty()) {
            const Visit visit = stack.back();
            stack.pop_back();
            order.push_back(visit);
            for (const auto& entry : nodes[visit.node].children) {
                const std::size_t child = entry.second;
                const std::size_t edgeLength = nodes[child].end - nodes[child].begin;
                stack.push_back({child, visit.depth + edgeLength});
            }
        }
        std::vector<unsigned char> sources(nodes.size(), 0);
        std::size_t best = 0;
        std::vector<std::size_t> starts;
        for (auto it = order.rbegin(); it != order.rend(); ++it) {
            const auto [id, depth] = *it;
            const Node& node = nodes[id];
            if (node.children.empty()) {
                const std::size_t start = text.size() - depth;
                if (start < separator) {
                    sources[id] = 1;
                } else if (start > separator && start < text.size() - 1) {
                    sources[id] = 2;
                }
                continue;
            }
            for (const auto& entry : node.children) {
                sources[id] |= sources[entry.second];
            }
            if (sources[id] == 3 && depth > 0 && depth >= best) {
                if (depth > best) {
                    best = depth;
                    starts.clear();
                }
                starts.push_back(node.end - depth);
            }
        }

        std::cout << best << '\n';
        const std::string_view view(text);
        for (std::size_t start : starts) {
            std::cout << view.substr(start, best) << '\n';
        }
    }
};

int main() {
    std::string first;
    std::string second;
    if (!(std::cin >> first >> second)) {
        return 1;
    }
    SuffixTree tree(std::move(first), second);
    tree.printLongestCommon();
}
