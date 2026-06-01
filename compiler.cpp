/**
 * University of Engineering and Technology, New Campus, Lahore
 * Department of Computer Science
 * Course: CSC303L - Compiler Construction (Open Ended Lab)
 * Language: C++ (Standard: C++17)
 */

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <regex>
#include <map>
#include <set>
#include <memory>
#include <iomanip>

using namespace std;

// ============================================================================
// 1. LEXICAL ANALYZER COMPONENTS (WITH COMMENT HANDLING)
// ============================================================================
enum class TokenType {
    KEYWORD, BOOLEAN, FLOAT_LIT, INT_LIT, ID, ASSIGN, 
    RELOP, OP, SEMI, COMMA, LPAREN, RPAREN, LBRACE, RBRACE, END_OF_FILE
};

struct Token {
    TokenType type;
    string value;
    int line;
    int column;

    string type_to_string() const {
        switch (type) {
            case TokenType::KEYWORD:    return "KEYWORD";
            case TokenType::BOOLEAN:    return "BOOLEAN";
            case TokenType::FLOAT_LIT:  return "FLOAT_LIT";
            case TokenType::INT_LIT:    return "INT_LIT";
            case TokenType::ID:         return "ID";
            case TokenType::ASSIGN:     return "ASSIGN";
            case TokenType::RELOP:      return "RELOP";
            case TokenType::OP:         return "OP";
            case TokenType::SEMI:       return "SEMI";
            case TokenType::COMMA:      return "COMMA";
            case TokenType::LPAREN:     return "LPAREN";
            case TokenType::RPAREN:     return "RPAREN";
            case TokenType::LBRACE:     return "LBRACE";
            case TokenType::RBRACE:     return "RBRACE";
            case TokenType::END_OF_FILE: return "EOF";
        }
        return "UNKNOWN";
    }
};

class Lexer {
private:
    string src;
    size_t pos = 0;
    int line = 1;
    int col = 1;
    vector<string> lex_errors;

public:
    Lexer(const string& source_code) : src(source_code) {}

    pair<vector<Token>, vector<string>> tokenize() {
        vector<Token> tokens;
        
        // Regular expressions for target C-like constructs
        regex keyword_regex("^(int|float|bool|if|else|while|for|return|input|output)\\b");
        regex bool_regex("^(true|false)\\b");
        regex float_regex("^\\d+\\.\\d+");
        regex int_regex("^\\d+");
        regex id_regex("^[a-zA-Z_][a-zA-Z0-9_]*");
        regex relop_regex("^(==|!=|<=|>=|<|>)");

        while (pos < src.length()) {
            // 1. Handle Whitespace & Newlines
            if (src[pos] == ' ' || src[pos] == '\t') {
                pos++; col++;
                continue;
            }
            if (src[pos] == '\n') {
                pos++; line++; col = 1;
                continue;
            }

            // 2. Handle Single-Line Comments (// ...)
            if (pos + 1 < src.length() && src[pos] == '/' && src[pos + 1] == '/') {
                pos += 2; // Skip '//'
                while (pos < src.length() && src[pos] != '\n') {
                    pos++;
                }
                // Leave '\n' to be handled by the newline tracker block above
                continue;
            }

            // 3. Handle Multi-Line Comments (/* ... */)
            if (pos + 1 < src.length() && src[pos] == '/' && src[pos + 1] == '*') {
                int start_line = line;
                int start_col = col;
                pos += 2; col += 2; // Skip '/*'
                
                bool closed = false;
                while (pos < src.length()) {
                    if (pos + 1 < src.length() && src[pos] == '*' && src[pos + 1] == '/') {
                        pos += 2; col += 2; // Skip '*/'
                        closed = true;
                        break;
                    }
                    if (src[pos] == '\n') {
                        line++; col = 1;
                    } else {
                        col++;
                    }
                    pos++;
                }
                
                if (!closed) {
                    lex_errors.push_back("Lexical Error: Unclosed multi-line comment starting at line " + to_string(start_line) + ", col " + to_string(start_col));
                }
                continue;
            }

            string sub = src.substr(pos);
            smatch match;

            // Match structural definitions
            if (regex_search(sub, match, keyword_regex)) {
                tokens.push_back({TokenType::KEYWORD, match.str(), line, col});
                col += match.length(); pos += match.length(); continue;
            }
            if (regex_search(sub, match, bool_regex)) {
                tokens.push_back({TokenType::BOOLEAN, match.str(), line, col});
                col += match.length(); pos += match.length(); continue;
            }
            if (regex_search(sub, match, float_regex)) {
                tokens.push_back({TokenType::FLOAT_LIT, match.str(), line, col});
                col += match.length(); pos += match.length(); continue;
            }
            if (regex_search(sub, match, int_regex)) {
                tokens.push_back({TokenType::INT_LIT, match.str(), line, col});
                col += match.length(); pos += match.length(); continue;
            }
            if (regex_search(sub, match, id_regex)) {
                tokens.push_back({TokenType::ID, match.str(), line, col});
                col += match.length(); pos += match.length(); continue;
            }
            if (regex_search(sub, match, relop_regex)) {
                tokens.push_back({TokenType::RELOP, match.str(), line, col});
                col += match.length(); pos += match.length(); continue;
            }

            // Match Single Character Operators/Delimiters
            char current = src[pos];
            if (current == '=') tokens.push_back({TokenType::ASSIGN, "=", line, col});
            else if (current == '+' || current == '-' || current == '*' || current == '/') tokens.push_back({TokenType::OP, string(1, current), line, col});
            else if (current == ';') tokens.push_back({TokenType::SEMI, ";", line, col});
            else if (current == ',') tokens.push_back({TokenType::COMMA, ",", line, col});
            else if (current == '(') tokens.push_back({TokenType::LPAREN, "(", line, col});
            else if (current == ')') tokens.push_back({TokenType::RPAREN, ")", line, col});
            else if (current == '{') tokens.push_back({TokenType::LBRACE, "{", line, col});
            else if (current == '}') tokens.push_back({TokenType::RBRACE, "}", line, col});
            else {
                lex_errors.push_back("Lexical Error: Illegal character '" + string(1, current) + "' at line " + to_string(line) + ", col " + to_string(col));
                pos++; col++; continue;
            }
            pos++; col++;
        }
        tokens.push_back({TokenType::END_OF_FILE, "$", line, col});
        return {tokens, {lex_errors}};
    }
};

// ============================================================================
// 2. SCOPED SYMBOL TABLE MANAGEMENT
// ============================================================================
struct Symbol {
    string name;
    string data_type; 
    string symbol_type; 
};

class SymbolTable {
public:
    map<string, Symbol> table;
    shared_ptr<SymbolTable> parent;
    string scope_name;

    SymbolTable(shared_ptr<SymbolTable> parent = nullptr, string name = "Global")
        : parent(parent), scope_name(name) {}

    bool insert(const string& name, const string& data_type, const string& symbol_type = "variable") {
        if (table.find(name) != table.end()) return false;
        table[name] = {name, data_type, symbol_type};
        return true;
    }

    Symbol* lookup(const string& name) {
        auto it = table.find(name);
        if (it != table.end()) return &(it->second);
        if (parent) return parent->lookup(name);
        return nullptr;
    }
};

// ============================================================================
// 3. PARSER ENGINE TRACING STRUCTURES
// ============================================================================
struct StackTraceRow {
    int step;
    string stack_state;
    string remaining_input;
    string production_action;
};

// ============================================================================
// 4. INTEGRATED PARSER WITH ADVANCED RECOVERY & VISUALIZATION
// ============================================================================
class MiniCompiler {
private:
    vector<Token> tokens;
    size_t pos = 0;
    int temp_counter = 0;
    int label_counter = 0;
    int trace_step_counter = 1;
    shared_ptr<SymbolTable> root_scope;
    
    set<string> syncTokens; 
    int errorCount = 0;
    vector<string> virtual_stack;

public:
    shared_ptr<SymbolTable> current_scope;
    vector<StackTraceRow> non_recursive_trace;
    vector<string> syntax_errors;
    vector<string> semantic_errors;
    vector<string> tac_instructions;
    vector<string> recovery_logs;

    MiniCompiler(const vector<Token>& tokens) : tokens(tokens) {
        root_scope = make_shared<SymbolTable>(nullptr, "Global");
        current_scope = root_scope;
        syncTokens = {";", "}", ")", "$"};
        virtual_stack = {"$", "Program"};
    }

    string new_temp() { return "t" + to_string(temp_counter++); }
    string new_label() { return "L" + to_string(label_counter++); }

    Token peek() {
        if (pos < tokens.size()) return tokens[pos];
        return {TokenType::END_OF_FILE, "$", -1, -1};
    }

    string get_remaining_input_string() {
        string res = "";
        for (size_t i = pos; i < tokens.size() && i < pos + 4; i++) {
            res += tokens[i].value + " ";
        }
        if (pos + 4 < tokens.size()) res += "...";
        return res;
    }

    string get_stack_string() {
        string res = "";
        for (auto it = virtual_stack.rbegin(); it != virtual_stack.rend(); ++it) {
            res += *it + " ";
        }
        return res;
    }

    void log_trace(string action) {
        non_recursive_trace.push_back({
            trace_step_counter++,
            get_stack_string(),
            get_remaining_input_string() + "$",
            action
        });
    }

    bool phraseLevelRecovery(string expected, Token found) {
        recovery_logs.push_back("[ERROR RECOVERY] Phrase-level recovery triggered");
        recovery_logs.push_back("  Expected component: '" + expected + "', Found character: '" + found.value + "' at line " + to_string(found.line));
        
        if (expected == ";") {
            recovery_logs.push_back("  [RECOVERY] Inserting missing token: ';'");
            return true; 
        }
        if (expected == ")") {
            recovery_logs.push_back("  [RECOVERY] Inserting missing closing parenthesis: ')'");
            return true;
        }
        return false; 
    }

    void panicModeRecovery(Token currentInput) {
        recovery_logs.push_back("[ERROR RECOVERY] Entering panic mode");
        while (pos < tokens.size()) {
            Token t = peek();
            if (syncTokens.find(t.value) != syncTokens.end()) {
                recovery_logs.push_back("  [RECOVERY] Found sync token boundary: '" + t.value + "'");
                if (t.type != TokenType::END_OF_FILE) pos++; 
                recovery_logs.push_back("  [RECOVERY] Synchronized parser execution safely.");
                break;
            }
            recovery_logs.push_back("  [RECOVERY] Skipping token: '" + t.value + "'");
            pos++;
        }
    }

    Token consume(TokenType expected_type, const string& expected_val = "") {
        Token tok = peek();
        if (tok.type != expected_type || (!expected_val.empty() && tok.value != expected_val)) {
            errorCount++;
            string expected_str = expected_val.empty() ? "Token Class" : expected_val;
            syntax_errors.push_back("Syntax Error at line " + to_string(tok.line) + ", col " + to_string(tok.column) + ": Expected '" + expected_str + "' but found '" + tok.value + "'");
            
            if (!phraseLevelRecovery(expected_str, tok)) {
                panicModeRecovery(tok);
            }
            return {TokenType::END_OF_FILE, "$", -1, -1};
        }
        
        log_trace("Match '" + tok.value + "'");
        if (!virtual_stack.empty() && virtual_stack.back() == expected_val) {
            virtual_stack.pop_back();
        }
        pos++;
        return tok;
    }

    void compile() {
        log_trace("Output Program -> StmtList");
        virtual_stack.pop_back(); 
        virtual_stack.push_back("StmtList");
        
        while (peek().type != TokenType::END_OF_FILE) {
            statement();
        }
        log_trace("Match '$'");
    }

    void statement() {
        Token tok = peek();
        if (tok.type == TokenType::KEYWORD && (tok.value == "int" || tok.value == "float" || tok.value == "bool")) {
            log_trace("Output StmtList -> DeclStmt StmtList");
            declaration_statement();
        } else if (tok.type == TokenType::ID) {
            log_trace("Output StmtList -> AssignStmt StmtList");
            assignment_statement();
        } else if (tok.type == TokenType::KEYWORD && tok.value == "if") {
            log_trace("Output StmtList -> IfStmt StmtList");
            if_statement();
        } else if (tok.type == TokenType::KEYWORD && tok.value == "while") {
            log_trace("Output StmtList -> WhileStmt StmtList");
            while_statement();
        } else if (tok.type == TokenType::KEYWORD && tok.value == "output") {
            log_trace("Output StmtList -> OutputStmt StmtList");
            output_statement();
        } else {
            errorCount++;
            syntax_errors.push_back("Syntax Error: Invalid statement starter token '" + tok.value + "' at line " + to_string(tok.line));
            panicModeRecovery(tok);
        }
    }

    void declaration_statement() {
        Token type_tok = peek(); pos++;
        log_trace("Match '" + type_tok.value + "'");
        Token id_tok = consume(TokenType::ID);
        
        if (id_tok.type != TokenType::END_OF_FILE) {
            bool unique = current_scope->insert(id_tok.value, type_tok.value);
            if (!unique) {
                semantic_errors.push_back("Semantic Error at line " + to_string(id_tok.line) + ": Variable '" + id_tok.value + "' already declared in this scope.");
            }
        }
        consume(TokenType::SEMI, ";");
    }

    void assignment_statement() {
        Token id_tok = consume(TokenType::ID);
        consume(TokenType::ASSIGN, "=");

        Symbol* var_symbol = current_scope->lookup(id_tok.value);
        if (id_tok.type != TokenType::END_OF_FILE && !var_symbol) {
            semantic_errors.push_back("Semantic Error at line " + to_string(id_tok.line) + ": Variable '" + id_tok.value + "' used before declaration.");
        }

        auto expr_res = expression();
        consume(TokenType::SEMI, ";");

        if (var_symbol && !expr_res.first.empty()) {
            if (var_symbol->data_type != expr_res.first) {
                semantic_errors.push_back("Semantic Error at line " + to_string(id_tok.line) + ": Type mismatch! Cannot assign '" + expr_res.first + "' to target '" + id_tok.value + "'.");
            }
        }
        if (id_tok.type != TokenType::END_OF_FILE && !expr_res.second.empty()) {
            tac_instructions.push_back(id_tok.value + " = " + expr_res.second);
        }
    }

    void if_statement() {
        consume(TokenType::KEYWORD, "if");
        consume(TokenType::LPAREN, "(");
        auto expr_res = expression();
        consume(TokenType::RPAREN, ")");

        if (!expr_res.first.empty() && expr_res.first != "bool") {
            semantic_errors.push_back("Semantic Error: Condition inside 'if' must evaluate to 'bool'.");
        }

        string label_true = new_label();
        string label_false = new_label();
        string label_end = new_label();

        if (!expr_res.second.empty()) {
            tac_instructions.push_back("if " + expr_res.second + " goto " + label_true);
            tac_instructions.push_back("goto " + label_false);
            tac_instructions.push_back(label_true + ":");
        }

        current_scope = make_shared<SymbolTable>(current_scope, "If True Block");
        block();
        current_scope = current_scope->parent;

        tac_instructions.push_back("goto " + label_end);
        tac_instructions.push_back(label_false + ":");

        if (peek().type == TokenType::KEYWORD && peek().value == "else") {
            consume(TokenType::KEYWORD, "else");
            current_scope = make_shared<SymbolTable>(current_scope, "If Else Block");
            block();
            current_scope = current_scope->parent;
        }
        tac_instructions.push_back(label_end + ":");
    }

    void while_statement() {
        consume(TokenType::KEYWORD, "while");
        string label_start = new_label();
        string label_body = new_label();
        string label_end = new_label();

        tac_instructions.push_back(label_start + ":");
        consume(TokenType::LPAREN, "(");
        auto expr_res = expression();
        consume(TokenType::RPAREN, ")");

        if (!expr_res.first.empty() && expr_res.first != "bool") {
            semantic_errors.push_back("Semantic Error: 'while' loop condition must evaluate to 'bool'.");
        }

        if (!expr_res.second.empty()) {
            tac_instructions.push_back("if " + expr_res.second + " goto " + label_body);
            tac_instructions.push_back("goto " + label_end);
            tac_instructions.push_back(label_body + ":");
        }

        current_scope = make_shared<SymbolTable>(current_scope, "While Block");
        block();
        current_scope = current_scope->parent;

        tac_instructions.push_back("goto " + label_start);
        tac_instructions.push_back(label_end + ":");
    }

    void output_statement() {
        consume(TokenType::KEYWORD, "output");
        consume(TokenType::LPAREN, "(");
        auto expr_res = expression();
        consume(TokenType::RPAREN, ")");
        consume(TokenType::SEMI, ";");

        if (!expr_res.second.empty()) {
            tac_instructions.push_back("param " + expr_res.second);
            tac_instructions.push_back("call output, 1");
        }
    }

    void block() {
        consume(TokenType::LBRACE, "{");
        while (peek().type != TokenType::RBRACE && peek().type != TokenType::END_OF_FILE) {
            statement();
        }
        consume(TokenType::RBRACE, "}");
    }

    pair<string, string> expression() {
        auto left_res = term();
        Token tok = peek();
        if (tok.type == TokenType::RELOP || tok.type == TokenType::OP) {
            Token op_tok = peek(); pos++;
            log_trace("Match '" + op_tok.value + "'");
            auto right_res = term();
            
            if (!left_res.first.empty() && !right_res.first.empty()) {
                string t_var = new_temp();
                string res_type = (op_tok.type == TokenType::RELOP) ? "bool" : left_res.first;
                tac_instructions.push_back(t_var + " = " + left_res.second + " " + op_tok.value + " " + right_res.second);
                return {res_type, t_var};
            }
        }
        return left_res;
    }

    pair<string, string> term() {
        Token tok = peek();
        if (tok.type == TokenType::INT_LIT) { pos++; log_trace("Match '" + tok.value + "'"); return {"int", tok.value}; }
        if (tok.type == TokenType::FLOAT_LIT) { pos++; log_trace("Match '" + tok.value + "'"); return {"float", tok.value}; }
        if (tok.type == TokenType::BOOLEAN) { pos++; log_trace("Match '" + tok.value + "'"); return {"bool", tok.value}; }
        if (tok.type == TokenType::ID) {
            pos++;
            log_trace("Match '" + tok.value + "'");
            Symbol* target = current_scope->lookup(tok.value);
            if (!target) {
                semantic_errors.push_back("Semantic Error at line " + to_string(tok.line) + ": Variable '" + tok.value + "' undeclared.");
                return {"unknown", tok.value};
            }
            return {target->data_type, tok.value};
        }
        return {"", ""};
    }

    void dump_symbol_table_recursive(shared_ptr<SymbolTable> scope, ostream& out) {
        if (!scope) return;
        out << "  Scope: " << scope->scope_name << "\n";
        for (const auto& [name, sym] : scope->table) {
            out << "    Identifier: '" << name << "' | Data Type: " << sym.data_type << " | Category: " << sym.symbol_type << "\n";
        }
        if (scope->parent) dump_symbol_table_recursive(scope->parent, out);
    }

    void write_report(const vector<Token>& tokens, const vector<string>& lex_errors) {
        ofstream out("output.txt");
        if (!out.is_open()) return;

        out << "=========================================================\n";
        out << "            COMPILER EXECUTION PIPELINE WORKLOG          \n";
        out << "=========================================================\n\n";

        out << "--- PHASE 1: LEXICAL ANALYSIS (TOKENS GENERATED) ---\n";
        for (const auto& tok : tokens) {
            out << "  Token(" << left << setw(10) << tok.type_to_string() << ", '" << setw(8) << tok.value << "')\n";
        }

        out << "\n--- PHASE 2A: LL(1) PREDICTIVE PARSING TABLE MATRIX ---\n";
        out << "-----------------------------------------------------------------------------------------------------\n";
        out << left << setw(15) << "| Non-Terminal" << setw(18) << "| type (int/flt)" << setw(15) << "| id" << setw(15) << "| =" << setw(15) << "| ;" << setw(15) << "| if/while" << "|\n";
        out << "-----------------------------------------------------------------------------------------------------\n";
        out << left << setw(15) << "| Program"      << setw(18) << "| StmtList"       << setw(15) << "| StmtList" << setw(15) << "| -"  << setw(15) << "| -"  << setw(15) << "| StmtList" << "|\n";
        out << left << setw(15) << "| StmtList"     << setw(18) << "| Stmt StmtList"  << setw(15) << "| Stmt S_L" << setw(15) << "| -"  << setw(15) << "| -"  << setw(15) << "| Stmt S_L" << "|\n";
        out << left << setw(15) << "| Statement"    << setw(18) << "| DeclStmt"       << setw(15) << "| AssignStmt" << setw(15) << "| -" << setw(15) << "| -"  << setw(15) << "| If/While" << "|\n";
        out << left << setw(15) << "| DeclStmt"     << setw(18) << "| Type id ;"      << setw(15) << "| -"        << setw(15) << "| -"  << setw(15) << "| -"  << setw(15) << "| -"       << "|\n";
        out << left << setw(15) << "| AssignStmt"   << setw(18) << "| -"              << setw(15) << "| id = E ;" << setw(15) << "| -"  << setw(15) << "| -"  << setw(15) << "| -"       << "|\n";
        out << "-----------------------------------------------------------------------------------------------------\n";

        out << "\n--- PHASE 2B: PREDICTIVE PARSER EXECUTION TRACE (STACK TRACKING) ---\n";
        out << "-----------------------------------------------------------------------------------------------------\n";
        out << left << setw(6) << "Step" << " | " << setw(25) << "Stack State" << " | " << setw(25) << "Remaining Input" << " | Action/Production Rule\n";
        out << "-----------------------------------------------------------------------------------------------------\n";
        for (const auto& row : non_recursive_trace) {
            out << left << setw(6) << row.step << " | " << setw(25) << row.stack_state << " | " << setw(25) << row.remaining_input << " | " << row.production_action << "\n";
        }

        out << "\n--- PHASE 3: SYMBOL TABLE MANAGEMENT ---\n";
        dump_symbol_table_recursive(current_scope, out);

        out << "\n--- PHASE 4: INTERMEDIATE CODE GENERATION ---\n";
        if (syntax_errors.empty() && lex_errors.empty()) {
            for (const auto& instr : tac_instructions) out << "  " << instr << "\n";
        } else {
            out << "  [TAC Suppressed]: Generation skipped due to structural validation errors.\n";
        }

        out << "\n=========================================================\n";
        out << "             ADVANCED ERROR RECOVERY TRACE DIAGRAM        \n";
        out << "=========================================================\n";
        if (recovery_logs.empty()) {
            out << "  No structural compilation errors encountered.\n";
        } else {
            for (const auto& log : recovery_logs) out << "  " << log << "\n";
        }

        out << "\n--- COMPILER DIAGNOSTIC SUMMARY LOG ---\n";
        out << "  Total Syntax Faults Tracked: " << errorCount << "\n";
        for (auto& err : lex_errors) out << "  * " << err << "\n";
        for (auto& err : syntax_errors) out << "  * " << err << "\n";
        for (auto& err : semantic_errors) out << "  * " << err << "\n";

        out.close();
    }
};

int main() {
    ifstream infile("input.txt");
    if (!infile.is_open()) {
        cerr << "Error: 'input.txt' missing from path.\n";
        return 1;
    }
    string source_code((istreambuf_iterator<char>(infile)), istreambuf_iterator<char>());
    infile.close();

    Lexer lexer(source_code);
    auto [tokens, lex_errors] = lexer.tokenize();

    MiniCompiler compiler(tokens);
    compiler.compile();
    compiler.write_report(tokens, lex_errors);

    cout << "[Pipeline Finished] View the structural results inside 'output.txt'.\n";
    return 0;
}
