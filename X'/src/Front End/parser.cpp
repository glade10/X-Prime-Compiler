#include "parser.h"
namespace XPC {
	template <typename T, typename U>
	inline bool contains(const std::vector<T>& v, const U& val) {
		return std::find(v.begin(), v.end(), val) != v.end();
	}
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

			if (opTok.val == "[") {
				next();
				Node idx = ParseExpression(0);
				if (!idx) return nullptr;
				Token curr = peek(0);
				if (curr.val != "]") {
					std::cout << "Unexpected token " << curr.val << "at " << curr.line << ':' << curr.col << '\n';
					return nullptr;
				}
				IndexNode acc(std::move(lhs), std::move(idx));
				return std::make_unique<IndexNode>(std::move(acc));
			}
			if (opTok.val == "(") {
				next();
				std::vector<Node> args;
				while (true) {
					Node arg = ParseExpression(0);
					if (!arg) return nullptr;
					Token curr = peek(0);
					args.push_back(std::move(arg));
					if (curr.val == ")") {
						break;
					}
					if (curr.val != ",") {
						std::cout << "Unexpected token " << curr.val << "at " << curr.line << ':' << curr.col << '\n';
						return nullptr;
					}
					next();
				}
				Token curr = peek(0);
				if (curr.val != ")") {
					std::cout << "Expected ')'; got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
					return nullptr;
				}
				next();
				lhs = std::make_unique<FunctionCallNode>(std::move(lhs), std::move(args));
				continue;
			}

			if (opTok.type != Operator) {
				if (isWord(opTok)) {
					std::cout << "Unexpected word " << opTok.val << " at " << opTok.line << ':' << opTok.col << '\n';
					return nullptr;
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
	Node Parser::ParseDeclaration() {
		Token curr = peek(0);
		if (curr.type == Identifier && !contains(typeTable, curr.val)) {
			std::cout << "Identifier '" << curr.val << "' is not a type. " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		if (curr.type != Keyword && curr.type != Identifier) {
			std::cout << "Unexpected token" << curr.val << " at " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		std::string type = curr.val;
		next();
		std::string name = next().val;
		if (peek(0).val == "=") {
			next();
		}
		else {
			std::cout << "Expected '='. " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		Node val = ParseExpression();
		curr = peek(0);
		if (curr.type != Semi) {
			if (curr.type == EndOfFile) {
				std::cout << "Unexpected end of file\n";
			} else{
				std::cout << "Unexpected token" << curr.val << " at " << curr.line << ':' << curr.col << '\n';
			}
			return nullptr;
		}
		return std::make_unique<DeclarationNode>(type, name, std::move(val));
	}
}