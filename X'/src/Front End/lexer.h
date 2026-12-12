#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include "../xpc.h"

namespace XPC {
	enum TokT {
		Directive,
		Keyword,
		Control,
		Identifier,
		Literal,
		Delimiter,
		Operator,
		Semi,
		EndOfFile
	};
	class XAPI Token {
	public:
		TokT type;
		int line;
		int col;
		std::string val;
		Token(TokT t, std::string v) : type(t), val(v) {};
		friend std::ostream& operator<<(std::ostream& os, const Token& self) {
			std::map<TokT, std::string> m = {
				{ TokT::Directive,  "Directive"  },
				{ TokT::Keyword,    "Keyword"    },
				{ TokT::Control,    "Control Keyword" },
				{ TokT::Identifier, "Identifier" },
				{ TokT::Literal,    "Literal"    },
				{ TokT::Delimiter,  "Delimiter"  },
				{ TokT::Operator,   "Operator"   },
				{TokT::Semi,        "Semicolon"  },
				{ TokT::EndOfFile,  "EOF"        }
			};
			os << "( ` " << self.val << " `, " << m.at(self.type) << " )";
			return os;
		}
	};
	class XAPI Lexer {
	public:
		std::vector<Token> Tokens;
		std::string input;
		std::vector<Token> Lex(std::string code);
	};
}