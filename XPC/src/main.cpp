#include "X'.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
int main(int argc, char** argv) {
	std::vector<std::string> args(argv, argv + argc);
	std::string fileName;
	bool printTok = false;
	bool printAST = false;
	for (auto arg : args) {
		if (!arg.empty() && arg[0] == '-') {
			if (arg == "-v" || arg == "--version") {
				std::cout << "X' Compiler version 0.1.0\n";
				return 0;
			}
			if (arg == "-t" || arg == "--tokens") {
				printTok = true;
			}
			if (arg == "-a" || arg == "--ast") {
				printAST = true;
			}
		}
		else {
			fileName = arg;
		}
	}
	std::fstream fs(fileName);
	std::ostringstream buf;
	buf << fs.rdbuf();
	std::string content = buf.str();
	std::vector<XPC::Token> tokens;
	XPC::Lexer lx;
	tokens = lx.Lex(content);
	if (printTok) {
		for (auto tok : tokens) std::cout << tok << '\n';
		return 0;
	}
	if (printAST) {
		XPC::Parser pr(lx);
		XPC::Node ast = pr.ParseDeclaration();
		if (!ast) return 0;
		ast->print();
	}
}