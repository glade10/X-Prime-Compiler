#include "lexer.h"
namespace XPC {
	std::vector<Token> Lexer::Lex(std::string code) {
		input = code;
		std::vector<std::string> Keywords = {
			"int",
			"uint",
			"float",
			"short",
			"long",
			"double",
			"bool",
			"str",
			"char",
			"i16",
			"i32",
			"i64",
			"ui8",
			"ui16",
			"ui32",
			"ui64",
			"f32",
			"f64",
			"auto",
			"typeof",
			"namespace",
			"enum",
			"struct",
			"func",
			"static",
			"const",
			"from",
			"as"
		};
		std::vector<std::string> Operators = {
			"||",
			"&&",
			"==",
			"!=",
			">",
			"<",
			">=",
			"<=",
			"+",
			"-",
			"*",
			"/",
			"^",
			"&",
			"|",
			"!",
			"~",
			"\\",
			"->",
			"%",
			"$",
			"?",
			".",
			"<<",
			">>",
			":",
			"=",
			"++",
			"--",
			"+=",
			"-=",
			"*=",
			"/=",
			"^=",
			"%=",
			"&=",
			"|=",
			"<<=",
			">>=",
			"\\=",
			"&&=",
			"||=",
			":="
		};
		std::vector<std::string> Directives = {
			"@import",
			"@define",
			"@exit",
			"@if",
			"@else",
			"@elif",
			"@endif",
			"@ifdef",
			"@ifndef"
		};
		std::vector ControlKeywords = {
			"if",
			"else",
			"while",
			"for",
			"break",
			"continue",
			"return"
		};
		std::vector<std::string> Delimiters = {
			"{",
			"}",
			"(",
			")",
			"[",
			"]",
			","
		};
		std::vector Literals = {
			"true",
			"false",
			"null"
		};
		int pos = 0;
		int line = 0;
		int col = 0;
		const int inps = input.size();
		std::sort(Keywords.begin(), Keywords.end(),
			[](std::string& a, std::string& b) {
				return a.size() > b.size();
			}
		);
		std::sort(Operators.begin(), Operators.end(),
			[](std::string a, std::string b) {
				return a.size() > b.size();
			}
		);
		std::sort(Directives.begin(), Directives.end(),
			[](std::string a, std::string b) {
				return a.size() > b.size();
			}
		);
		std::sort(Delimiters.begin(), Delimiters.end(),
			[](std::string a, std::string b) {
				return a.size() > b.size();
			}
		);
		std::sort(Literals.begin(), Literals.end(),
			[](std::string a, std::string b) {
				return a.size() > b.size();
			}
		);
		while (true) {
			//EOF check
			if (pos >= inps) {
				Tokens.push_back(Token(EndOfFile, ""));
				break;
			}
			unsigned char c = input[pos];

			//Blank Check
			if (std::isblank(c)) {
				col++;
				pos++;
			}
			if (c == '\n') {
				pos++;
				col = 0;
				line++;
			}

			//Word check
			if (std::isalpha(c) || c == '_') {
				std::string txt = "";
				while (std::isalnum(c) || c == '_') {
					txt += c;
					pos++;
					col++;
					if (pos < inps) {
						c = input[pos];
					} 
					else {
						break;
					}
				}
				if (std::find(Keywords.begin(), Keywords.end(), txt) != Keywords.end()) {
					Tokens.push_back(Token(Keyword, txt));
				}
				else if (std::find(ControlKeywords.begin(), ControlKeywords.end(), txt) != ControlKeywords.end()) {
					Tokens.push_back(Token(Control, txt));
				}
				else if (std::find(Literals.begin(), Literals.end(), txt) != Literals.end()) {
					Tokens.push_back(Token(Literal, txt));
				}
				else {
					Tokens.push_back(Token(Identifier, txt));
				}
			}

			//Number Check
			if (std::isdigit(c)) {
				std::string txt = "";
				while (std::isdigit(c)) {
					txt += c;
					pos++;
					col++;
					if (pos < inps) {
						c = input[pos];
					}
					else {
						break;
					}
				}
				Tokens.push_back(Token(Literal, txt));
			}

			//Operator check
			for (auto& op : Operators) {
				if (pos >= inps) {
					continue;
				}
				if (input.compare(pos, op.size(), op) == 0) {
					Tokens.push_back(Token(Operator, op));
					pos += op.size();
					col += op.size();
					break;
				}
			}

			//Delimeter check
			for (auto& del : Delimiters) {
				if (pos >= inps) {
					continue;
				}
				if (input.compare(pos, del.size(), del) == 0) {
					Tokens.push_back(Token(Delimiter, del));
					pos += del.size();
					col += del.size();
					break;
				}
			}

			//Directive check
			for (auto& dir : Directives) {
				if (pos >= inps) {
					continue;
				}
				if (input.compare(pos, dir.size(), dir) == 0) {
					Tokens.push_back(Token(Directive, dir));
					pos += dir.size();
					col += dir.size();
					break;
				}
			}

			//Semi check
			if (c == ';') {
				Tokens.push_back(Token(Semi, ";"));
				pos++;
				col++;
			}
			//Char check
			if (c == '\'') {
				int off = 2;
				if (pos + 1 < inps && input[pos+1] == '\\') {
					off += 1;
				}
				if (pos + off < inps && input[pos+off] == '\'') {
					Tokens.push_back(Token(Literal, input.substr(pos, off + 1)));
					pos += off + 1;
					col += off + 1;
				}
				else {
					std::cerr << "Char longer than 1 character, or char unterminated. At " << line << ':' << col << ".\n";
					std::abort();
				}
			}
			//String check
			if (c == '\"') {
				std::string str;
				str += c;
				int icol = col;
				while (true) {
					pos++;
					col++;
					if (pos >= inps) {
						std::cerr << "Unterminated string at " << line << ':' << icol << '\n';
						std::abort();
					}
					c = input[pos];
					str += c;
					if (c == '\\') {
						str += c;
						pos++;
						col++;
						if (pos >= inps) {
							std::cerr << "Can't escape EOF.";
							std::abort();
						}
						c = input[pos];
						str += c;
						continue;
					}
					if (c == '\"') {
						Tokens.push_back(Token(Literal, str));
						pos++;
						col++;
						break;
					}
				}
			}
		}
		return Tokens;
	}
}