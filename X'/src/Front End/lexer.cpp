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
			"from",
			"as",
			"raw"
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
			":=",
			"...",
			"=>"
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
		std::vector Modifiers = {
			"static",
			"inline",
			"const",
			"pure",
			"ptr"
		};
		int pos = 0;
		int line = 0;
		int col = 0;
		const size_t inps = input.size();
		std::sort(Keywords.begin(), Keywords.end(),
			[](std::string_view a, std::string_view b) {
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
		std::sort(Modifiers.begin(), Modifiers.end(),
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
			//Comment Check
			if (c == '#') {
				while (code[pos++] != '\n') col++;
				continue;
			}
			if (code[pos] == '/' && code[pos+1] == '*') {
				pos += 2;
				while (!(code[pos++] == '*' && code[pos++] == '/')) col++;
				continue;
			}
			//Blank Check
			if (std::isblank(c)) {
				col++;
				pos++;
				continue;
			}
			if (c == '\n') {
				pos++;
				col = 0;
				line++;
				continue;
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
					Tokens.push_back(Token(Keyword, txt, line+1, col+1 - txt.length()));
				}
				else if (std::find(ControlKeywords.begin(), ControlKeywords.end(), txt) != ControlKeywords.end()) {
					Tokens.push_back(Token(Control, txt, line+1, col+1 - txt.length()));
				}
				else if (std::find(Literals.begin(), Literals.end(), txt) != Literals.end()) {
					Tokens.push_back(Token(Primitive, txt, line+1, col+1 - txt.length()));
				}
				else if (std::find(Modifiers.begin(), Modifiers.end(), txt) != Modifiers.end()) {
					Tokens.push_back(Token(Modifier, txt, line+1, col+1 - txt.length()));
				}
				else {
					Tokens.push_back(Token(Identifier, txt, line+1, col+1 - txt.length()));
				}
				continue;
			}

			//Number Check
			if (c == '0' && pos + 1 < inps && (input[pos + 1] == 'x' || input[pos + 1] == 'b')) {
				pos++;
				col++;
				if (pos >= input.length()) {
					Tokens.push_back(Token(Number, "0", line + 1, col));
					break;
				}
				if (input[pos] == 'x') {
					pos++;
					col++;
					if (pos >= input.length()) {
						std::cerr << "Expected hexadecimal value after '0x'. Got end of file. " << line + 1 << col - 1 << '\n';
						failed = true;
						break;
					}
					std::string txt = "0x";
					c = input[pos];
					if (std::isalnum(c) && !std::isxdigit(c)) {
						std::cerr << "Can only have 0-9, A-F in hexadecimal numbers. " << line + 1 << col - 1 << '\n';
						failed = true;
						continue;
					}
					while (std::isxdigit(c)) {
						txt += c;
						pos++;
						col++;
						if (pos >= input.length()) break;
						c = input[pos];
						if (std::isalnum(c) && !std::isxdigit(c)) {
							std::cerr << "Can only have 0-9, A-F in hexadecimal numbers. " << line + 1 << ':' << col + 1 - txt.length() << '\n';
							failed = true;
							continue;
						}
					}
					Tokens.push_back(Token(Number, txt, line + 1, col + 1 - txt.length()));
					continue;
				}
				if (input[pos] == 'b') {
					pos++;
					col++;
					if (pos >= input.length()) {
						std::cerr << "Expected binary value after '0b'. Got end of file. " << line + 1 << ':' << col - 1 << '\n';
						failed = true;
						break;
					}
					std::string txt = "0b";
					c = input[pos];
					if (std::isalnum(c) && c != '0' && c != '1') {
						std::cerr << "Can only have 0 or 1 in binary numbers. " << line + 1 << ':' << col - 1 << '\n';
						failed = true;
						continue;
					}
					while (c == '0' || c == '1') {
						txt += c;
						pos++;
						col++;
						if (pos >= input.length()) break;
						c = input[pos];
						if (std::isalnum(c) && c != '0' && c != '1') {
							std::cerr << "Can only have 0 or 1 in binary numbers. " << line + 1 << ':' << col + 1 - txt.length() << '\n';
							failed = true;
							continue;
						}
					}
					Tokens.push_back(Token(Number, txt, line + 1, col + 1 - txt.length()));
					continue;
				}
			}
			if (std::isdigit(c) || (c == '.' && pos + 1 < inps && std::isdigit(input[pos+1]))) {
				std::string txt = "";
				bool dpDetected = false;
				while (std::isdigit(c) || c == '.') {
					if (c == '.') {
						if (dpDetected) {
							std::cerr << "Unexpected '.' at " << line << ':' << col << '\n';
							break;
						}
						else {
							dpDetected = true;
						}
					}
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
				Tokens.push_back(Token(Number, txt, line+1, col+1 - txt.length()));
				continue;
			}
			//Operator check
			{
				bool shouldContinue = false;
				for (auto& op : Operators) {
					if (pos >= inps) {
						continue;
					}
					if (input.compare(pos, op.size(), op) == 0) {
						Tokens.push_back(Token(Operator, op, line+1, col+1 - op.length()));
						pos += op.size();
						col += op.size();
						shouldContinue = true;
						break;
					}
					continue;
				}
				if (shouldContinue) continue;
			}

			//Delimeter check
			{
				bool shouldContinue = false;
				for (auto& del : Delimiters) {
					if (pos >= inps) {
						continue;
					}
					if (input.compare(pos, del.size(), del) == 0) {
						Tokens.push_back(Token(Delimiter, del, line+1, col+1 - del.length()));
						pos += del.size();
						col += del.size();
						shouldContinue = true;
						break;
					}
					continue;
				}
				if (shouldContinue) continue;
			}
			//Directive check
			{
				bool succeed = false;
				for (auto& dir : Directives) {
					if (pos >= inps) {
						continue;
					}
					if (input.compare(pos, dir.size(), dir) == 0) {
						Tokens.push_back(Token(Directive, dir, line+1, col+1 - dir.length()));
						pos += dir.size();
						col += dir.size();
						succeed = true;
						break;
					}
				}
				if (succeed) continue;
			}
			//Semi check
			if (c == ';') {
				Tokens.push_back(Token(Semi, ";", line+1, col));
				pos++;
				col++;
				continue;
			}
			//Char check
			if (c == '\'') {
				int off = 2;
				if (pos + 1 < inps && input[pos+1] == '\\') {
					off += 1;
				}
				if (pos + off < inps && input[pos+off] == '\'') {
					Tokens.push_back(Token(Char, input.substr(pos, off + 1), line+1, col - off));
					pos += off + 1;
					col += off + 1;
				}
				else {
					std::cerr << "Char longer than 1 character, or unterminated. At " << line << ':' << col << ".\n";
					failed = true;
				}
				continue;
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
						failed = true;
						break;
					}
					c = input[pos];
					str += c;
					if (c == '\\') {
						str += c;
						pos++;
						col++;
						if (pos >= inps) {
							std::cerr << "Can't escape EOF.";
							failed = true;
							break;
						}
						c = input[pos];
						str += c;
						continue;
					}
					if (c == '\"') {
						Tokens.push_back(Token(String, str, line+1, col+1 - str.length()));
						pos++;
						col++;
						break;
					}
				}
				continue;
			}
			std::cerr << "Unidentified Character: " << c << '\n';
			failed = true;
			pos++;
			col++;
		}
		return Tokens;
	}
}