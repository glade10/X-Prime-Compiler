#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include "../xpc.h"

namespace XPC {
	enum TokT {
		Null,
		Directive,
		Keyword,
		Control,
		Identifier,
		Delimiter,
		Operator,
		Semi,
		String,
		Char,
		Number,
		Primitive,
		Modifier,
		EndOfFile
	};
	class XAPI Token {
	public:
		TokT type;
		int line;
		int col;
		std::string val;
		Token(TokT t = Null, std::string v = "", int line = 0, int col = 0) : type(t), val(v), line(line), col(col) {};
		friend std::ostream& operator<<(std::ostream& os, const Token& self) {
			std::map<TokT, std::string> m = {
				{ TokT::Directive,  "Directive"  },
				{ TokT::Keyword,    "Keyword"    },
				{ TokT::Control,    "Control Keyword" },
				{ TokT::Identifier, "Identifier" },
				{ TokT::Number,     "Number"    },
				{ TokT::Char,       "Character" },
				{ TokT::String,     "String" },
				{ TokT::Delimiter,  "Delimiter"  },
				{ TokT::Operator,   "Operator"   },
				{ TokT::Semi,       "Semicolon"  },
				{ TokT::Modifier,   "Modifier" },
				{ TokT::EndOfFile,  "EOF"        }
			};
			os << "(  " << self.val << " , " << m.at(self.type) << " )";
			return os;
		}
	};
	class XAPI Lexer {
	public:
		std::vector<Token> Tokens;
		std::string input;
		std::vector<Token> Lex(std::string code);
		bool failed = false;
	};
}