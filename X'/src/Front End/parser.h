#pragma once
#include "lexer.h"
#include <memory>
#include <format>
#include <vector>
#include <string_view>
#include <string>
#include <unordered_map>
namespace XPC {
	class CodeGenCtx {
	public:
		int currentRegisterID = 1;
		int currentLabelID = 1;
		std::string output = "";
		std::vector< std::unordered_map<std::string, std::string> > table;
		std::string newRegister() {
			return std::format("%{}", currentRegisterID++);
		}
		std::string newLabel(std::string_view prefix) {
			return std::format("{}{}", prefix, currentLabelID++);
		}
		std::string getRegister(int scope, std::string variableName) {
			return table[scope].at(variableName);
		}
		void emitLabel(std::string_view name) {
			output += std::format("{}:\n", name);
		}
		void emit(std::string_view instruction) {
			output += std::format(" {}\n", instruction);
		}
	};
	class ASTNode {
	public:
		virtual ~ASTNode() = default;
		virtual std::string generateIR(CodeGenCtx&) = 0;
	};
	class Parser {
	public:
		Lexer& TokenStream;
		explicit Parser(Lexer& stream) : TokenStream(stream) {}
		std::unique_ptr<ASTNode> Root;
		std::unique_ptr<ASTNode> ParseExpression();
		std::unique_ptr<ASTNode> ParseIf();
		std::unique_ptr<ASTNode> ParseWhile();
		std::unique_ptr<ASTNode> ParseFor();
	private:
	};
}