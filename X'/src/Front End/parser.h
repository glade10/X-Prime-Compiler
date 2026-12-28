#include "lexer.h"
#include <memory>
#include <string>
#include <map>
#include <format>
#include <concepts>
#include <limits>
#include <vector>
#include <sstream>
#include <iostream>
#include <algorithm>
#define INTINF std::numeric_limits<int>::max()
namespace XPC {
	class ASTNode;
	typedef std::unique_ptr<ASTNode> Node;
	class CodeGenContext {
	public:
		void emit();
		void emitLabel();
		void newRegister();
		std::string getSym(std::string);

	private:
		std::string IR;
		int registerI = 0;
		int labelI = 0;
		std::map<std::string, std::string> symTable;
	};
	class ASTNode {
	protected: 
		ASTNode() = default;
	public:
		virtual ~ASTNode() = default;
		virtual std::string genIR(CodeGenContext&) {
			return "";
		}
		virtual void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const {
			os << *this;
		}
		friend std::ostream& operator<<(std::ostream& os, const ASTNode& self) {
			return os;
		}
	};
	class LeafNode : public ASTNode {
	public:
		std::string value;
		TokT type;
		LeafNode(Token tok) : type(tok.type), value(tok.val) {}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "Leaf Node: " << value << '\n';
		}
	};
	class BinaryOppNode : public ASTNode {
	public:
		std::string op;
		Node lhs;
		Node rhs;
		template <typename A, typename B>
		requires std::derived_from<A, ASTNode> && std::derived_from<B, ASTNode>
		BinaryOppNode(std::string opName, A a, B b) {
			lhs = std::make_unique<A>(std::move(a));
			rhs = std::make_unique<B>(std::move(b));
			op = opName;
		}
		BinaryOppNode(std::string opName, Node a, Node b) {
			lhs = std::move(a);
			rhs = std::move(b);
			op = opName;
		}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "Binary Operator Node: " << op << '\n';
			std::string chP = prf + (isLast ? "\t" : "│\t");
			if (lhs) lhs->print(os, chP, false);
			if (rhs) rhs->print(os, chP, true);
		}
	};
	class UnaryOppNode : public ASTNode {
	public:
		std::string op;
		Node opperand;
		template <typename T>
		requires std::derived_from<T, ASTNode>
		UnaryOppNode(std::string opName, T opp) {
			opperand = std::make_unique<T>(std::move(opp));
			op = opName;
		}
		UnaryOppNode(std::string opName, Node opp) {
			opperand = std::move(opp);
			op = opName;
		}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "Unary Operator Node: " << op << '\n';
			std::string chP = prf + (isLast ? "\t" : "│\t");
			if (opperand) opperand->print(os, chP, true);
		}
	};
	class IndexNode : public ASTNode {
	public:
		Node source;
		Node index;
		IndexNode(Node src, Node idx) : source(std::move(src)), index(std::move(idx)) {}
		template <typename Src, typename Idx>
		requires std::derived_from<Src, ASTNode> && std::derived_from<Idx, ASTNode>
		IndexNode(Src src, Idx idx) : source(std::make_unique<Src>(src)), index(std::make_unique<Idx>(idx)) {}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "Index Node\n";
			std::string chP = prf + (isLast ? "\t" : "│\t");
			if (source) source->print(os, chP, false);
			if (index) index->print(os, chP, true);
		}
	};
	class FunctionCallNode : public ASTNode {
	public:
		Node funcName;
		std::vector<Node> args;
		FunctionCallNode(Node func) : funcName(std::move(func)) {};
		FunctionCallNode(Node func, std::vector<Node> argsi) : funcName(std::move(func)), args(std::move(argsi)) {}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "Function Call Node\n";
			std::string chP = prf + (isLast ? "\t" : "│\t");
			if (funcName) funcName->print(os, chP, false);
			for (size_t i = 0; i < args.size(); i++) {
				if (args[i]) {
					bool islst = i + 1 == args.size();
					if (args[i]) args[i]->print(os, chP, islst);
				}
			}
		}
		void appendNode(Node node) {
			args.push_back(std::move(node));
		}
	};
	class DeclarationNode : public ASTNode {
	public:
		std::string type;
		std::string name;
		Node val;
		DeclarationNode(std::string t, std::string n, Node v) : type(t), name(n), val(std::move(v)) {}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "Declaration Node: " << type << ' ' << name << '\n';
			std::string chP = prf + (isLast ? "\t" : "│\t");
			if (val) val->print(os, chP, true);
		}
	};
	class ProgramRootNode : public ASTNode {
	public:
		std::vector<Node> children;
		template <typename T>
			requires std::derived_from<T, ASTNode>
		void appendNode(T node) {
			Node ptr = std::make_unique<T>(std::move(node));
			children.push_back(std::move(ptr));
		}
		void appendNode(Node node) {
			children.push_back(std::move(node));
		}
	};
	class XAPI Parser {
	public:
		Parser(const Parser&) = delete;
		Parser& operator=(const Parser&) = delete;
		explicit Parser(Lexer L) : stream(std::move(L)) {}
		Node ParseNud();
		Node ParseExpression(int minbp = 0);
		Node ParseDeclaration();
	private:
		int streamPtr = 0;
		ProgramRootNode Root;
		Lexer stream;
		std::map<std::string, std::pair<int, int>> precedences = {
			{ "->",{ 0, 1 } },

			{ "=",{ 10, 10 } },{ "+=",{ 10, 10 } },{ "-=",{ 10, 10 } },
			{ "*=",{ 10, 10 } },{ "/=",{ 10, 10 } },{ "^=",{ 10, 10 } },
			{ "%=",{ 10, 10 } },{ "&=",{ 10, 10 } },{ "|=",{ 10, 10 } },
			{ "<<=",{ 10, 10 } },{ ">>=",{ 10, 10 } },{ "\\=",{ 10, 10 } },
			{ "&&=",{ 10, 10 } },{ "||=",{ 10, 10 } },{ ":=",{ 10, 10 } },

			{ "||",{ 20, 21 } },{ "&&",{ 20, 21 } },

			{ "==",{ 30, 31 } },{ "!=",{ 30, 31 } },
			{ ">",{ 30, 31 } },{ "<",{ 30, 31 } },
			{ ">=",{ 30, 31 } },{ "<=",{ 30, 31 } },

			{ "+",{ 40, 41 } },{ "-",{ 40, 41 } },

			{ "*",{ 50, 51 } },{ "/",{ 50, 51 } },{ "%",{ 50, 51 } },

			{ "^",{ 60, 60 } },

			{ "&",{ 70, 71 } },{ "|",{ 70, 71 } },{ "\\",{ 70, 71 } },
			{ "<<",{ 70, 71 } },{ ">>",{ 70, 71 } },

			{ "!",{ -1, 70 } },{ "~",{ -1, 70 } },
			{ "$",{ -1, 70 } },{ "?",{ -1, 70 } },
			{ "++",{ 70, -1 } },{ "--",{ 70, -1 } },

			{ ".",{ 80, 81 } },
		};
		std::vector<std::string> typeTable;
		inline bool isWord(Token t);
		inline bool isOpp(Token t);
		inline bool isPrefix(Token op);
		inline bool isSuffix(Token op);
		int prefixPrecedence(Token tok);
		inline std::pair<int, int> precedence(Token op) {
			if (precedences.contains(op.val)) {
				return precedences.at(op.val);
			}
			else {
				return { 0,0 };
			}
		}
		Token next() {
			if (streamPtr >= stream.Tokens.size()) return Token(EndOfFile);
			return stream.Tokens[streamPtr++];
		}
		Token peek(int s = 1) {
			if (streamPtr + s >= stream.Tokens.size()) return Token(EndOfFile);
			return stream.Tokens[streamPtr + s];
		}
	};
}