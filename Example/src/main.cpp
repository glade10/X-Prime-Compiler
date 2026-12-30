#include "X'.h"
#include <fstream>
#include <sstream>
#include <iostream>
int main() {
	std::fstream file("C:/Users/CJ/Projects/X'/Example/compile/eg.xpm");

	if (!file.is_open()) {
		std::cerr << "Couldn't open file.\n";
		return 1;
	}

	std::ostringstream buf;
	buf << file.rdbuf();

	std::string content = buf.str();
	XPC::Lexer l;
	std::vector<XPC::Token> tok;
	tok = l.Lex(content);
	if (l.failed) {
		std::cout << "Lexing failed\n";
		return 0;
	}
	XPC::Parser p(l);
	XPC::Node e = p.Parse();
	if (e == nullptr) {
		std::cout << "AST Initialization failed\n";
		return 0;
	}
	e->print();
	return 0;
}