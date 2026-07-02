#include <fstream>
#include <iostream>

#include "../include/parser.hpp"
#include "../include/reverse_index.hpp"

#include <ostream>
#include <sstream>
#include <string>
#include <vector>

int main(int argc, char **argv) {
    if (argc <= 1) {
        std::cout << "Error: pass a file as first argument" << std::endl;
        return 1;
    }

    std::ifstream t {argv[1]};
    std::stringstream input;
    input << t.rdbuf();
    rev_index::RevIndex id {input.str()};

    std::cout << "Enter queries" << std::endl;

    std::string query;
    std::getline(std::cin, query);
    while (query != ":q") {
        try {
            rev_index::ParsedQuery ast = rev_index::parse_input(query);

            std::vector<size_t> result;
            id.query(ast, result);
            if (result.size() == 0) { std::cout << "Not found" << std::endl << std::endl; }
            for (auto i : result) { std::cout << i << ' '; }
            std::cout << std::endl;
        } catch (const rev_index::ParseException &e) {
            std::cerr << e.what() << std::endl;
            std::getline(std::cin, query);
            continue;
        }

        std::getline(std::cin, query);
    }

    return 0;
}
