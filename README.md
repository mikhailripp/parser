# Reverse Index Search Engine

A text search engine written in C++ that uses a Reverse (Inverted) Index to query and filter text. The project includes a custom parser and supports boolean search queries.

## Features

* Custom Query Language: Supports exact word matching and logical operators (and, or, not).
* Parser & AST: Validates raw query strings and builds an Abstract Syntax Tree (AST) for query execution, handling syntax errors.
* Reverse Index: A data structure that maps words to the exact lines where they appear in the provided text.
* Frequency Sorting: Allows sorting and limiting the search results based on the frequency of specific words.
* Query Execution: Evaluates AST queries against the index using set operations.

## Query Syntax Example

Search words must be enclosed in double quotes ("). The "not" operator has the highest precedence. Explicit parentheses are required when combining "and" and "or" operations.

Example:
"foo" and ("bar" or not "baz")

## Implementation Details

* Written in C++.
* Core parser definitions are based on parser_definitions.hpp.
* The AST structure and search operations are built to meet the project's performance benchmarks.
