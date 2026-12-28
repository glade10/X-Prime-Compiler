#include "parser.h"
namespace XPC {
	inline bool Parser::isOpp(Token T) {
		return T.type == Operator;
	}
	inline bool Parser::isWord(Token T) {
		return
			T.type == Number ||
			T.type == String ||
			T.type == Identifier ||
			T.type == Keyword;
	}
	int Parser::prefixPrecedence(Token tok) {
		if (precedence(tok).first == -1) return precedence(tok).second;
		if (tok.val == "+") return 200;
		if (tok.val == "-") return 200;
		return 0;
	}
	inline bool Parser::isPrefix(Token T) {
		if (!isOpp(T)) return false;
		return prefixPrecedence(T) != 0;
	}
	inline bool Parser::isSuffix(Token T) {
		return precedence(T).second == -1;
	}
	Node Parser::ParseNud() {
		Token opTok = next();
		if (isPrefix(opTok)) {
			Node opperand = ParseExpression(prefixPrecedence(opTok));
			if (!opperand) return nullptr;
			return std::make_unique<UnaryOppNode>(opTok.val, std::move(opperand));
		}
		if (isWord(opTok)) {
			return std::make_unique<LeafNode>(opTok);
		}
		if (opTok.val == "(") {
			Node expr = ParseExpression();
			Token t = peek(0);
			if (t.val != ")") {
				std::cout << "Can not have " << t.val << " in parentheses. " << t.line << ':' << t.col;
				return nullptr;
			}
			next();
			return expr;
		}
		std::cout << "Unexpected Token: " << opTok << '\n';
		return nullptr;
	}
	Node Parser::ParseExpression(int minbp) {
		Node lhs = ParseNud();
		if (!lhs) return nullptr;
		while (true) {
			Token opTok = peek(0);
			if (opTok.type != Operator) {
				if (isWord(opTok)) {
					std::cout << "Unexpected word " << opTok.val << " at " << opTok.line << ':' << opTok.col << '\n';
				}
				break;
			}
			std::pair<int, int> prec = precedence(opTok);
			if (prec.first < minbp) {
				break;
			}
			next();
			Node rhs = ParseExpression(prec.second);
			if (!rhs) return nullptr;
			lhs = std::make_unique<BinaryOppNode>(opTok.val, std::move(lhs), std::move(rhs));
		}
		return lhs;
	}
}