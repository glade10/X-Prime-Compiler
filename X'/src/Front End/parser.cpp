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
			T.type == Keyword ||
			T.type == Modifier;
	}
	int Parser::prefixPrecedence(Token tok) {
		if (precedence(tok).first == -1) return precedence(tok).second;
		if (tok.val == "+") return 200;
		if (tok.val == "-") return 200;
		return 0;
	}
	int Parser::suffixPrecedence(Token tok) {
		if (precedence(tok).second == -1) return precedence(tok).second;
		return 0;
	}
	inline bool Parser::isPrefix(Token T) {
		if (!isOpp(T)) return false;
		return prefixPrecedence(T) != 0;
	}
	inline bool Parser::isSuffix(Token T) {
		return precedence(T).second == -1;
	}
	bool Parser::isType() {
		int initialStreamPtr = streamPtr;
		Token curr;
		while (true) {
			curr = current();
			if (curr.type != Modifier) break;
			next();
		}
		//Get first token and check if it's a type on its own
		curr = current();
		if (curr.type != Identifier && curr.type != Modifier && curr.type != Keyword) return false;
		next();
		while (current().val == ".") {
			next();
			if (current().type != Identifier) {
				streamPtr = initialStreamPtr;
				return false;
			}
			next();
		}
		while (current().val == "[") {
			int depth = 0;
			do {
				if (current().type == EndOfFile) {
					streamPtr = initialStreamPtr;
					return false;
				}
				if (current().val == "[") depth++;
				else if (current().val == "]") depth--;
				next();
			} while (depth > 0);
		}
		bool res = (current().type == Identifier);
		streamPtr = initialStreamPtr;
		return res;
	}
	Node Parser::ParseType() {
		Token curr = current();
		if (curr.type != Identifier && curr.type != Keyword && curr.type != Modifier) {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected identifier\n";
			return nullptr;
		}
		Node lhs = std::make_unique<LeafNode>(curr);
		next();
		while (true) {
			Token opTok = current();
			if (opTok.val != ".") {
				prev();
				break;
			}
			next();
			curr = next();
			if (curr.type != Identifier) {
				std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected identifier\n";
				return nullptr;
			}
			lhs = std::make_unique<BinaryOppNode>(".", std::move(lhs), std::make_unique<LeafNode>(curr));
		}
		next();
		if(current().val != "[") return lhs;
		next();
		while (true) {
			curr = current();
			if (curr.val == "]") {
				lhs = std::make_unique<ArrayTypeNode>(std::move(lhs), nullptr);
				next();
				curr = current();
				if (curr.val != "[") {
					return lhs;
				}
				next();
				continue;
			}
			Node size = ParseExpression();
			if (!size) return nullptr;
			curr = current();
			if (curr.val != "]") {
				std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected ']'\n";
				return nullptr;
			}
			next();
			lhs = std::make_unique<ArrayTypeNode>(std::move(lhs), std::move(size));
			curr = current();
			if (curr.val != "[") {
				return lhs;
			}
			next();
		}
	}
	Node Parser::ParseNud() {
		Token opTok = current();
		if (isPrefix(opTok)) {
			next();
			Node opperand = ParseExpression(prefixPrecedence(opTok));
			if (!opperand) return nullptr;
			return std::make_unique<UnaryOppNode>(opTok.val, std::move(opperand));
		}
		if (opTok.val == "cast") {
			return ParseCast();
		}
		if (isWord(opTok)) {
			next();
			Token nextTok = current();
			Node word = std::make_unique<LeafNode>(opTok);
			if (isSuffix(nextTok)) {
				next();
				return std::make_unique<UnaryOppNode>(nextTok.val, std::move(word));
			}
			return word;
		}
		if (opTok.val == "(") {
			next();
			Node expr = ParseExpression();
			Token t = current();
			if (t.val != ")") {
				std::cout << "Can not have " << t.val << " in parentheses. " << t.line << ':' << t.col;
				return nullptr;
			}
			next();
			return expr;
		}
		std::cout << "Unexpected token " << opTok.val << " is not a valid nud. " << opTok.line << ':' << opTok.val << '\n';
		return nullptr;
	}
	Node Parser::ParseExpression(int minbp) {
		Node lhs = ParseNud();
		if (!lhs) return nullptr;
		while (true) {
			Token opTok = current();

			if (opTok.val == "[") {
				if (90 < minbp) break;
				next();
				Node idx = ParseExpression(0);
				if (!idx) return nullptr;
				Token curr = current();
				if (curr.val != "]") {
					std::cout << "Unexpected token '" << curr.val << "at " << curr.line << ':' << curr.col << ". Expected ']'\n";
					return nullptr;
				}
				next();
				lhs = std::make_unique<IndexNode>(std::move(lhs), std::move(idx));
				continue;
			}
			if (opTok.val == "(") {
				if (80 < minbp) break;
				next();
				std::vector<Node> args;
				bool isArgs = current().val != ")";
				if (isArgs) {
					while (true) {
						Node arg = ParseExpression(0);
						if (!arg) return nullptr;
						Token curr = current();
						args.push_back(std::move(arg));
						if (curr.val == ")") {
							break;
						}
						if (curr.val != ",") {
							std::cout << "Unexpected token '" << curr.val << "at " << curr.line << ':' << curr.col << ". Expected ','\n";
							return nullptr;
						}
						next();
					}
				}
				Token curr = current();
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
					std::cout << "Unexpected word '" << opTok.val << "' at " << opTok.line << ':' << opTok.col << '\n';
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
	Node Parser::ParseDeclaration(bool fromFunction, bool forEach) {
		std::vector<std::string> mods;
		Token curr;
		while (true) {
			curr = current();
			if (curr.type == Modifier) {
				mods.push_back(curr.val);
			}
			else {
				break;
			}
			next();
		}
		curr = current();
		if (curr.type != Keyword && curr.type != Identifier) {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		std::string typeName = curr.val;
		if (typeName == "func") {
			return ParseFuncDecl(mods);
		}
		Node type = ParseType();
		if (!type) return nullptr;
		std::string name;
		bool vardic = false;
		curr = current();
		if (curr.val == "...") {
			vardic = true;
			next();
			name = next().val;
		}
		else {
			name = next().val;
		}
		if (current().val == "=") {
			next();
		}
		else if (current().type == Semi || (fromFunction && (current().val == "," || current().val == ")")) || (forEach && current().val == ":")) {
			return std::make_unique<DeclarationNode>(std::move(type), name, nullptr, mods, vardic);
		}
		else {
			std::cout << "Expected '=' or ';'. " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		Node val = ParseExpression();
		curr = current();
		if (curr.type != Semi && !(fromFunction && (current().val == "," || current().val == ")"))) {
			if (curr.type == EndOfFile) {
				std::cout << "Unexpected end of file\n";
			}
			else {
				std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << '\n';
			}
			return nullptr;
		}
		return std::make_unique<DeclarationNode>(std::move(type), name, std::move(val), mods, vardic);
	}
	Node Parser::ParseIf() {
		Token curr = current();
		if (curr.val != "if") {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected 'if'\n";
			return nullptr;
		}
		next();
		curr = next();
		if (curr.val != "(") {
			std::cout << "Expected '('; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		Node condition = ParseExpression();
		if (!condition) return nullptr;
		curr = current();
		if (curr.val != ")") {
			std::cout << "Expected ')'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		next();
		curr = next();
		if (curr.val != "{") {
			std::cout << "Expected '{'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		Node body = Parse(true);
		curr = current();
		if (curr.val != "}") {
			std::cout << "Expected '}'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		return std::make_unique<IfNode>(std::move(condition), std::move(body));
	}
	Node Parser::ParseWhile() {
		Token curr = current();
		if (curr.val != "while") {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected 'while'\n";
			return nullptr;
		}
		next();
		curr = next();
		if (curr.val != "(") {
			std::cout << "Expected '('; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		Node condition = ParseExpression();
		if (!condition) return nullptr;
		curr = current();
		if (curr.val != ")") {
			std::cout << "Expected ')'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		next();
		curr = next();
		if (curr.val != "{") {
			std::cout << "Expected '{'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		Node body = Parse(true);
		curr = current();
		if (curr.val != "}") {
			std::cout << "Expected '}'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		return std::make_unique<WhileNode>(std::move(condition), std::move(body));
	}
	Node Parser::ParseFor() {
		Token curr = current();
		Node init;
		Node cond;
		Node step;
		Node body;
		if (curr.val != "for") {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected 'for'\n";
			return nullptr;

		}
		next();
		curr = next();
		if (curr.val != "(") {
			std::cout << "Expected '('; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}

		curr = current();
		if (curr.type == Semi) {
			init = nullptr;
		}
		else if (isType()) {
			init = ParseDeclaration(false, true);
		} 
		else {
			init = ParseExpression();
		}
		if (current().val == ":") {
			Node var = std::move(init);
			Node arr;
			next();
			arr = ParseExpression();
			if (!arr) return nullptr;
			if (current().val != ")") {
				curr = current();
				std::cout << "Expected ')'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
				return nullptr;
			}
			next();

			if (current().type == Semi) {
				return std::make_unique<ForEachNode>(std::move(var), std::move(arr), nullptr);
			}
			else {
				next();
				body = Parse(true);
				return std::make_unique<ForEachNode>(std::move(var), std::move(arr), std::move(body));
			}
		}
		if (current().type != Semi) {
			curr = current();
			std::cout << "Expected ';'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		next();

		curr = current();
		if (curr.type == Semi) {
			cond = nullptr;
		}
		else {
			cond = ParseExpression();
		}
		if (current().type != Semi) {
			curr = current();
			std::cout << "Expected ';'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		next();

		curr = current();
		if (curr.val == ")") {
			step = nullptr;
		}
		else {
			step = ParseExpression();
		}
		if (current().val != ")") {
			curr = current();
			std::cout << "Expected ')'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		next();

		if (current().type == Semi) {
			return std::make_unique<ForNode>(std::move(init), std::move(cond), std::move(step));
		}
		else {
			next();
			body = Parse(true);
			return std::make_unique<ForNode>(std::move(init), std::move(cond), std::move(step), std::move(body));
		}
	}
	Node Parser::ParseFuncDecl(std::vector<std::string> mods = {}) {
		Token curr = current();
		if (curr.val != "func") {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected 'func'\n";
			return nullptr;
		}
		next();
		Node type;
		std::string name;
		curr = current();
		Token pk2 = peek();
		if (curr.type == Keyword) {
			type = std::make_unique<LeafNode>(next());
			name = next().val;
		}
		else if (curr.type == Identifier && (pk2.type == Identifier || pk2.val == ".")) {
			type = ParseType();
			name = next().val;
		}
		else if (curr.type == Identifier) {
			name = curr.val;
			type = nullptr;
			next();
		}
		curr = next();
		if (curr.type == Semi) {
			return std::make_unique<FunctionDeclarationNode>(mods, std::move(type), name, std::vector<Node>{}, nullptr);
		}
		if (curr.val != "=") {
			std::cout << "Expected '='; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		curr = current();
		if (curr.val != "(") {
			std::cout << "Expected '('; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		next();
		bool isArgs = current().val != ")";
		std::vector<Node> args;
		while (isArgs) {
			Node arg = ParseDeclaration(true);
			curr = current();
			if (!arg) return nullptr;
			args.push_back(std::move(arg));
			if (curr.val == ")") break;
			if (curr.val != ",") {
				std::cout << "Expected ',' or ')'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
				return nullptr;
			}
			next();
		}
		next();
		curr = current();
		if (curr.type == Semi) {
			return std::make_unique<FunctionDeclarationNode>(mods, std::move(type), name, std::move(args), nullptr);
		}
		if (curr.val != "->") {
			std::cout << "Expected '->'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		next();
		curr = current();
		if (curr.val != "{") {
			std::cout << "Expected '{'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		next();
		Node body = Parse(true);
		if (!body) return nullptr;
		curr = current();
		if (curr.val != "}") {
			if (curr.type == EndOfFile) {
				std::cout << "Unexpected end of file' at " << curr.line << ':' << curr.col << '\n';
				return nullptr;
			}
		}
		next();
		if (curr.type == Semi) next();
		return std::make_unique <FunctionDeclarationNode>(mods, std::move(type), name, std::move(args), std::move(body));
	}
	Node Parser::ParseImport() {
		std::string mod;
		std::string func;
		std::string als;
		Token curr = current();
		if (curr.val != "@import") {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected '@import'\n";
			return nullptr;
		}
		next();
		curr = current();
		if (curr.val != "{") {
			std::cout << "Expected '{'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
		}
		next();
		curr = current();
		std::string fieldA;
		while (curr.val != "}") {
			if (curr.type == EndOfFile) {
				std::cout << "Unexpected end of file' at " << curr.line << ':' << curr.col << '\n';
				return nullptr;
			}
			if (curr.type != Identifier && curr.val != ".") {
				std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Modules can only contain identifiers and '.'\n";
				return nullptr;
			}
			fieldA += curr.val;
			next();
			curr = current();
		}
		next();
		curr = current();
		if (curr.type == Semi) {
			next();
			mod = fieldA;
			return std::make_unique<ModuleImportNode>(mod);
		}
		func = fieldA;
		if (curr.val == "as") {
			std::cout << "Unexpected 'as'. Import syntax is: @import {module} | @import {function} from {module} [as {alias}]. " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		if (curr.val != "from") {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected 'from'\n";
			return nullptr;
		}
		next();
		curr = next();
		if (curr.val != "{") {
			std::cout << "Expected '{'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		std::string fieldB;
		curr = current();
		if (curr.type == String) {
			fieldB = curr.val;
			next();
		}
		else {
			while (curr.val != "}") {
				if (curr.type == EndOfFile) {
					std::cout << "Unexpected end of file' at " << curr.line << ':' << curr.col << '\n';
					return nullptr;
				}
				if (curr.type != Identifier && curr.val != ".") {
					std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Modules can only contain identifiers and '.'\n";
					return nullptr;
				}
				fieldB += curr.val;
				next();
				curr = current();
			}
		}
		mod = fieldB;
		next();
		curr = current();
		if (curr.type == Semi) {
			next();
			return std::make_unique<ModuleImportNode>(mod, func);
		}
		if (curr.val != "as") {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected 'as'\n";
			return nullptr;
		}
		next();
		curr = current();
		if (curr.val != "{") {
			std::cout << "Expected '{'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		next();
		curr = current();
		std::string fieldC;
		while (curr.val != "}") {
			if (curr.type == EndOfFile) {
				std::cout << "Unexpected end of file' at " << curr.line << ':' << curr.col << '\n';
				return nullptr;
			}
			if (curr.type != Identifier && curr.val != ".") {
				std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Modules can only contain identifiers and '.'\n";
				return nullptr;
			}
			fieldC += curr.val;
			next();
			curr = current();
		}
		next();
		curr = current();
		if (curr.type == Semi) {
			next();
			als = fieldC;
			return std::make_unique<ModuleImportNode>(mod, func, als);
		}
		std::cout << "Expected ';'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
		return nullptr;
	}
	Node Parser::ParseExitCode() {
		Token curr = current();
		if (curr.val != "@exit") {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected '@exit'\n";
			return nullptr;
		}
		next();
		curr = next();
		if (curr.type != Identifier && curr.type != Number) {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected identifier or number\n";
			return nullptr;
		}
		return std::make_unique<ExitCodeNode>(curr.val);
	}
	Node Parser::ParseDirective() {
		Token curr = current();
		if (curr.val == "@import") return ParseImport();
		if (curr.val == "@exit") return ParseExitCode();
		return nullptr;
	}
	Node Parser::ParseStruct() {
		Token curr = current();
		if (curr.val != "struct") {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected 'struct'\n";
			return nullptr;
		}
		next();
		curr = current();
		if (curr.type != Identifier) {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Struct names can only be identifiers\n";
			return nullptr;
		}
		std::string name = curr.val;
		next();
		curr = next();
		if (curr.type == Semi) {
			return std::make_unique<StructNode>(name, nullptr);
		}
		if (curr.val != "{") {
			std::cout << "Expected '{'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		Node body = Parse(true);
		if (!body) return nullptr;
		curr = current();
		if (curr.val != "}") {
			if (curr.type == EndOfFile) {
				std::cout << "Unexpected end of file' at " << curr.line << ':' << curr.col << '\n';
			}
			else {
				std::cout << "Expected '{'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			}
			return nullptr;
		}
		next();
		typeTable.push_back(name);
		return std::make_unique<StructNode>(name, std::move(body));
	}
	Node Parser::ParseReturn() {
		Token curr = current();
		if (curr.val != "return") {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected 'return'\n";
			return nullptr;
		}
		next();
		Node value = ParseExpression();
		if (!value) return nullptr;
		if (current().type != Semi) {
			std::cout << "Expected ';'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		next();
		return std::make_unique<ReturnNode>(std::move(value));
	}
	Node Parser::ParseEnum() {
		Token curr = current();
		if (curr.val != "enum") {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected 'enum'\n";
			return nullptr;
		}
		next();
		curr = current();
		if (curr.type != Identifier) {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Enum names can only be identifiers\n";
			return nullptr;
		}
		std::string name = curr.val;
		next();
		curr = next();
		if (curr.type == Semi) {
			return std::make_unique<EnumNode>(name, nullptr);
		}
		if (curr.val != "{") {
			std::cout << "Expected '{'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		Node body = Parse(true, true);
		if (!body) return nullptr;
		curr = current();
		if (curr.val != "}") {
			if (curr.type == EndOfFile) {
				std::cout << "Unexpected end of file' at " << curr.line << ':' << curr.col << '\n';
			}
			else {
				std::cout << "Expected '{'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			}
			return nullptr;
		}
		next();
		typeTable.push_back(name);
		return std::make_unique<EnumNode>(name, std::move(body));
	}
	Node Parser::ParseNamespace() {
		Token curr = current();
		if (curr.val != "namespace") {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected 'namespace'\n";
			return nullptr;
		}
		next();
		curr = current();
		if (curr.type != Identifier) {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Namespace names can only be identifiers\n";
			return nullptr;
		}
		std::string name = curr.val;
		next();
		curr = next();
		if (curr.type == Semi) {
			return std::make_unique<NamespaceNode>(name, nullptr);
		}
		if (curr.val != "{") {
			std::cout << "Expected '{'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		Node body = Parse(true);
		if (!body) return nullptr;
		curr = current();
		if (curr.val != "}") {
			if (curr.type == EndOfFile) {
				std::cout << "Unexpected end of file' at " << curr.line << ':' << curr.col << '\n';
			}
			else {
				std::cout << "Expected '{'; Got " << curr.val << ". " << curr.line << ':' << curr.col << '\n';
			}
			return nullptr;
		}
		next();
		return std::make_unique<NamespaceNode>(name, std::move(body));
	}
	Node Parser::ParseCast() {
		Token curr = current();
		if (curr.val != "cast") {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected 'cast'\n";
			return nullptr;
		}
		next(); curr = current();
		if (curr.val != "(") {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected '(' after 'cast'\n";
			return nullptr;
		}
		next();
		std::vector<std::string> mods;
		while (true) {
			curr = current();
			if (curr.type == Modifier) {
				mods.push_back(curr.val);
			}
			else {
				break;
			}
			next();
		}
		curr = current();
		if (curr.type != Keyword && curr.type != Identifier) {
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << '\n';
			return nullptr;
		}
		Node type = ParseType();
		if (!type) return nullptr;
		curr = current();
		if (curr.val != ",") {
			if (curr.val == ")") {
				std::cout << "Unexpected token ')' at " << curr.line << ':' << curr.col << ". cast takes two arguments \n";
				return nullptr;
			}
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected ','\n";
			return nullptr;
		}
		next();
		Node val = ParseExpression();
		curr = current();
		if (curr.val != ")") {
			if (curr.val == ",") {
				std::cout << "Unexpected token ',' at " << curr.line << ':' << curr.col << ". cast takes two arguments \n";
				return nullptr;
			}
			std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << ". Expected ','\n";
			return nullptr;
		}
		next();
		return std::make_unique<CastNode>(mods, std::move(type), std::move(val));
	}
	Node Parser::Parse(bool close, bool fromCommaSeparatedBlock) {
		ScopeNode Root;
		while (true) {
			Token curr = current();
			if (curr.type == Semi || (fromCommaSeparatedBlock && curr.val == ",")) {
				next();
				continue;
			}
			if (curr.val == "struct") {
				Node code = ParseStruct();
				if (!code) return nullptr;
				Root.appendNode(std::move(code));
				continue;
			}
			if (curr.val == "enum") {
				Node code = ParseEnum();
				if (!code) return nullptr;
				Root.appendNode(std::move(code));
				continue;
			}
			if (curr.val == "namespace") {
				Node code = ParseNamespace();
				if (!code) return nullptr;
				Root.appendNode(std::move(code));
				continue;
			}
			if (curr.val == "return") {
				Node code = ParseReturn();
				if (!code) return nullptr;
				Root.appendNode(std::move(code));
				continue;
			}
			if (curr.val == "}") {
				return std::make_unique<ScopeNode>(std::move(Root));
			}
			if (curr.val == "{") {
				next();
				Node code = Parse(true);
				if (!code) return nullptr;
				Root.appendNode(std::move(code));
				next();
				continue;
			}
			if (curr.type == EndOfFile) {
				if (close) {
					std::cout << "Expected matching }; Unexpected end of file.\n";
					return nullptr;
				}
				return std::make_unique<ScopeNode>(std::move(Root));
			}
			if (curr.type == Keyword || curr.type == Modifier || isType()) {
				Node code = ParseDeclaration();
				if (!code) return nullptr;
				Root.appendNode(std::move(code));
				continue;
			}
			if (curr.type == Directive) {
				Node code = ParseDirective();
				if (!code) return nullptr;
				Root.appendNode(std::move(code));
				continue;
			}
			if (curr.type == Control) {
				Node code;
				if (curr.val == "if") {
					code = ParseIf();
				}
				else if (curr.val == "while") {
					code = ParseWhile();
				}
				else if (curr.val == "for") {
					code = ParseFor();
				}
				if (!code) return nullptr;
				Root.appendNode(std::move(code));
				next();
				continue;
			}
			//std::cout << "Parsing Expression at " << curr.line << ':' << curr.col << '\n';
			Node code = ParseExpression();
			if (!code) return nullptr;
			curr = current();
			if (curr.type != Semi && (!fromCommaSeparatedBlock || (curr.val != "," && curr.val != "}"))) {
				if (curr.type == EndOfFile) {
					std::cout << "Unexpected end of file\n";
				}
				else {
					std::cout << "Unexpected token '" << curr.val << "' at " << curr.line << ':' << curr.col << '\n';
				}
				return nullptr;
			}
			Root.appendNode(std::move(code));
			if (fromCommaSeparatedBlock && (curr.val == ",") || curr.val == ";")
				next();
			continue;
		}
	}
}