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
template <typename T>
std::ostream& operator<<(std::ostream& os, std::vector<T> vec) {
	for (size_t i = 0; i < vec.size(); i++) {
		const auto& item = vec[i];
		os << item;
		if (i + 1 < vec.size()) {
			os << " ";
		}
	}
	return os;
}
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
	class ScopeNode : public ASTNode {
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
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "Scope Node\n";
			std::string chP = prf + (isLast ? "\t" : "│\t");
			for (size_t i = 0; i < children.size(); i++) {
				const auto& child = children[i];
				if (child) child->print(os, chP, i + 1 == children.size());
			}
		}
	};
	class LeafNode : public ASTNode {
	public:
		std::string value;
		TokT type;
		LeafNode(Token tok) : type(tok.type), value(tok.val) {}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "Leaf Node" << (value == "" ? " " : ": ") << value << '\n';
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
			if (funcName) funcName->print(os, chP, args.size() == 0);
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
		Node type;
		std::string name;
		std::vector<std::string> modifiers;
		bool vardic;
		Node val;
		DeclarationNode(Node t, std::string n, Node v, std::vector<std::string> modf = {}, bool vd = false) : type(std::move(t)), name(n), val(std::move(v)), modifiers(modf), vardic(vd) {}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << (vardic ? "Variadic " : "") << "Declaration Node: " << modifiers
				<< (modifiers.size() == 0 ? "" : " ") << name << '\n';
			std::string chP = prf + (isLast ? "\t" : "│\t");
			if (type) type->print(os, chP, !val);
			if (val) val->print(os, chP, true);
		}
	};
	class IfNode : public ASTNode {
	public:
		Node condition;
		Node body;
		IfNode(Node cond, Node bod) : condition(std::move(cond)), body(std::move(bod)) {}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "If Node\n";
			std::string chP = prf + (isLast ? "\t" : "│\t");
			if (condition) condition->print(os, chP, !body);
			if (body) body->print(os, chP, true);
		}
	};
	class WhileNode : public ASTNode {
	public:
		Node condition;
		Node body;
		WhileNode(Node cond, Node bod) : condition(std::move(cond)), body(std::move(bod)) {}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "While Node\n";
			std::string chP = prf + (isLast ? "\t" : "│\t");
			if (condition) condition->print(os, chP, !body);
			if (body) body->print(os, chP, true);
		}
	};
	class ForNode : public ASTNode {
	public:
		Node initializer;
		Node condition;
		Node step;
		Node body;
		ForNode(Node init = nullptr, Node cond = nullptr, Node stp = nullptr, Node bod = nullptr) : initializer(std::move(init)), condition(std::move(cond)), step(std::move(stp)), body(std::move(bod)) {}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "For Node\n";
			std::string chP = prf + (isLast ? "\t" : "│\t");
			if (initializer) initializer->print(os, chP, !condition && !step );
			if (condition) condition->print(os, chP, !step && !body);
			if (step) step->print(os, chP, !body);
			if (body) body->print(os, chP, true);
		}
	};
	class FunctionDeclarationNode : public ASTNode {
	public:
		std::vector<std::string> modifiers;
		Node type;
		std::string name;
		std::vector<Node> args;
		Node body;
		FunctionDeclarationNode(std::vector<std::string> modf = {}, Node t = nullptr, std::string n = "", std::vector<Node> a = {}, Node bod = nullptr) : modifiers(modf), type(std::move(t)), name(n), args(std::move(a)), body(std::move(bod)) {}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "Function node: "
				<< (modifiers.size() == 0 ? "" : " ") << " " << name << '\n';
			std::string chP = prf + (isLast ? "\t" : "│\t");
			if (type) type->print(os, chP, args.size() == 0 && !body);
			for (size_t i = 0; i < args.size(); i++) {
				const auto& arg = args[i];
				bool isLast = i + 1 == args.size();
				if(arg) arg->print(os, chP, !body && isLast);
			}
			if (body) body->print(os, chP, true);
		}
	};
	class ModuleImportNode : public ASTNode {
	public:
		std::string modl;
		std::string subfunction;
		std::string alias;
		ModuleImportNode(std::string mod, std::string func = "", std::string als = "") {
			modl = mod;
			subfunction = func;
			if (als == "") {
				alias = func;
			}
			else {
				alias = als;
			}
		}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "Module Import Node: ";
			if (subfunction != "") {
				if (alias != subfunction) {
					os << alias << "(alias of " << subfunction << " : " << modl << ")\n";
				}
				else {
					os << subfunction << " : " << modl << '\n';
				}
			}
			else {
				os << modl << "\n";
			}
		}
	};
	class ExitCodeNode : public ASTNode {
	public:
		std::string code;
		ExitCodeNode(std::string cd) : code(cd) {}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "Exit Code Node: " << code << "\n";
		}
	};
	class StructNode : public ASTNode {
	public:
		std::string name;
		Node body;
		StructNode(std::string nm, Node bod) : name(nm), body(std::move(bod)) {}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "Structure Node: " << name << "\n";
			std::string chP = prf + (isLast ? "\t" : "│\t");
			if (body) body->print(os, chP, true);
		}
	};
	class ReturnNode : public ASTNode {
	public:
		Node value;
		ReturnNode(Node v) : value(std::move(v)) {}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "Return Node\n";
			std::string chP = prf + (isLast ? "\t" : "│\t");
			if (value) value->print(os, chP, true);
		}
	};
	class EnumNode : public ASTNode {
	public:
		std::string name;
		Node body;
		EnumNode(std::string nm, Node bod) : name(nm), body(std::move(bod)) {}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "Enum Node: " << name << "\n";
			std::string chP = prf + (isLast ? "\t" : "│\t");
			if (body) body->print(os, chP, true);
		}
	};
	class NamespaceNode : public ASTNode {
	public:
		std::string name;
		Node body;
		NamespaceNode(std::string nm, Node bod) : name(nm), body(std::move(bod)) {}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "Namespace Node: " << name << "\n";
			std::string chP = prf + (isLast ? "\t" : "│\t");
			if (body) body->print(os, chP, true);
		}
	};
	class ArrayTypeNode : public ASTNode {
	public:
		Node type;
		Node size;
		ArrayTypeNode(Node t, Node s) : type(std::move(t)), size(std::move(s)) {}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "Array Type Node\n";
			std::string chP = prf + (isLast ? "\t" : "│\t");
			if (type) type->print(os, chP, !size);
			if (size) size->print(os, chP, true);
		}
	};
	class ForEachNode : public ASTNode {
	public:
		Node variable;
		Node array;
		Node body;
		ForEachNode(Node var = nullptr, Node arr = nullptr, Node bod = nullptr) : variable(std::move(var)), array(std::move(arr)), body(std::move(bod)) {}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "For Each Node\n";
			std::string chP = prf + (isLast ? "\t" : "│\t");
			if (variable) variable->print(os, chP, !array && !body);
			if (array) array->print(os, chP, !body);
			if (body) body->print(os, chP, true);
		}
	};
	class CastNode : public ASTNode {
	public:
		std::vector<std::string> typeModifiers;
		Node type;
		Node val;
		CastNode(std::vector<std::string> mods = {}, Node t = nullptr, Node v = nullptr) : typeModifiers(mods), type(std::move(t)), val(std::move(v)) {}
		void print(std::ostream& os = std::cout, const std::string& prf = "", bool isLast = true) const override {
			os << prf << (isLast ? "└──" : "├──") << "Cast Node: " << typeModifiers
				<< (typeModifiers.size() == 0 ? "" : " ") << "\n";
			std::string chP = prf + (isLast ? "\t" : "│\t");
			if (type) type->print(os, chP, !val);
			if (val) val->print(os, chP, true);
		}
	};
	class XAPI Parser {
	public:
		Parser(const Parser&) = delete;
		Parser& operator=(const Parser&) = delete;
		explicit Parser(Lexer L) : stream(std::move(L)) {}
		Node ParseNud();
		Node ParseExpression(int minbp = 0);
		Node ParseDeclaration(bool fromFunction = false, bool forEach = false);
		Node ParseIf();
		Node ParseWhile();
		Node ParseFor();
		Node ParseFuncDecl(std::vector<std::string> mods);
		Node ParseDirective();
		Node ParseImport();
		Node ParseExitCode();
		Node ParseStruct();
		Node ParseReturn();
		Node ParseEnum();
		Node ParseNamespace();
		Node ParseType();
		Node ParseCast();
		Node Parse(bool close = false, bool fromCommaSeparatedBlock = false);
	private:
		int streamPtr = 0;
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
			{ "=>",{ 80, 81 } },
			{ ".",{ 100, 101 } },
		};
		std::vector<std::string> typeTable;
		std::vector<std::string> namespaceStack;
		inline bool isWord(Token t);
		inline bool isOpp(Token t);
		inline bool isPrefix(Token op);
		inline bool isSuffix(Token op);
		bool isType();
		int prefixPrecedence(Token tok);
		int suffixPrecedence(Token tok);
		inline std::pair<int, int> precedence(Token op) {
			if (precedences.contains(op.val)) {
				return precedences.at(op.val);
			}
			else {
				return { 0,0 };
			}
		}
		inline Token next() {
			if (streamPtr >= stream.Tokens.size()) return Token(EndOfFile);
			return stream.Tokens[streamPtr++];
		}
		inline Token prev() {
			if (streamPtr <= 0) return Token(EndOfFile);
			return stream.Tokens[streamPtr--];
		}
		inline Token peek(int s = 1) {
			if (streamPtr + s >= stream.Tokens.size()) return Token(EndOfFile);
			return stream.Tokens[streamPtr + s];
		}
		inline Token current() {
			return stream.Tokens[streamPtr];
		}
	};
}