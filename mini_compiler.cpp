
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <regex>
#include <unordered_map> 
#include <set>
#include <memory>
#include <iomanip>

using namespace std;

// ============================================================================
// 1. LEXICAL ANALYZER (SCANNER)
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
        regex keyword_regex("^(int|float|bool|if|else|while|for|return|input|output)\\b");
        regex bool_regex("^(true|false)\\b");
        regex float_regex("^\\d+\\.\\d+");
        regex int_regex("^\\d+");
        regex id_regex("^[a-zA-Z_][a-zA-Z0-9_]*");
        regex relop_regex("^(==|!=|<=|>=|<|>)");

        while (pos < src.length()) {
            if (src[pos] == ' ' || src[pos] == '\t') { pos++; col++; continue; }
            if (src[pos] == '\n') { pos++; line++; col = 1; continue; }

            // Handle Single-Line Comments
            if (pos + 1 < src.length() && src[pos] == '/' && src[pos + 1] == '/') {
                pos += 2;
                while (pos < src.length() && src[pos] != '\n') pos++;
                continue;
            }

            // Handle Multi-Line Comments
            if (pos + 1 < src.length() && src[pos] == '/' && src[pos + 1] == '*') {
                pos += 2; col += 2;
                bool closed = false;
                while (pos < src.length()) {
                    if (pos + 1 < src.length() && src[pos] == '*' && src[pos + 1] == '/') {
                        pos += 2; col += 2; closed = true; break;
                    }
                    if (src[pos] == '\n') { line++; col = 1; } else { col++; }
                    pos++;
                }
                if (!closed) lex_errors.push_back("Lexical Error: Unclosed multi-line comment");
                continue;
            }

            string sub = src.substr(pos);
            smatch match;

            if (regex_search(sub, match, keyword_regex)) { tokens.push_back({TokenType::KEYWORD, match.str(), line, col}); col += match.length(); pos += match.length(); continue; }
            if (regex_search(sub, match, bool_regex)) { tokens.push_back({TokenType::BOOLEAN, match.str(), line, col}); col += match.length(); pos += match.length(); continue; }
            if (regex_search(sub, match, float_regex)) { tokens.push_back({TokenType::FLOAT_LIT, match.str(), line, col}); col += match.length(); pos += match.length(); continue; }
            if (regex_search(sub, match, int_regex)) { tokens.push_back({TokenType::INT_LIT, match.str(), line, col}); col += match.length(); pos += match.length(); continue; }
            if (regex_search(sub, match, id_regex)) { tokens.push_back({TokenType::ID, match.str(), line, col}); col += match.length(); pos += match.length(); continue; }
            if (regex_search(sub, match, relop_regex)) { tokens.push_back({TokenType::RELOP, match.str(), line, col}); col += match.length(); pos += match.length(); continue; }

            char current = src[pos];
            if (current == '=') tokens.push_back({TokenType::ASSIGN, "=", line, col});
            else if (current == '+' || current == '-' || current == '*' || current == '/') tokens.push_back({TokenType::OP, string(1, current), line, col});
            else if (current == ';') tokens.push_back({TokenType::SEMI, ";", line, col});
            else if (current == ',') tokens.push_back({TokenType::COMMA, ",", line, col});
            else if (current == '(') tokens.push_back({TokenType::LPAREN, "(", line, col});
            else if (current == ')') tokens.push_back({TokenType::RPAREN, ")", line, col});
            else if (current == '{') tokens.push_back({TokenType::LBRACE, "{", line, col});
            else if (current == '}') tokens.push_back({TokenType::RBRACE, "}", line, col});
            else { lex_errors.push_back("Lexical Error: Illegal char '" + string(1, current) + "' at line " + to_string(line)); pos++; col++; continue; }
            pos++; col++;
        }
        tokens.push_back({TokenType::END_OF_FILE, "$", line, col});
        return {tokens, {lex_errors}};
    }
};

// ============================================================================
// 2. SCOPED SYMBOL TABLE MANAGEMENT
// ============================================================================
struct SymbolInfo {
    string name;
    string type;
    string scope;
    string memoryLocation; 
    int size;
    int lineNumber;
    string value;
};

class SymbolTable {
public:
    unordered_map<string, SymbolInfo> table;
    shared_ptr<SymbolTable> parent;
    string scope_name;
    int scope_level;
    int mem_offset;

    SymbolTable(shared_ptr<SymbolTable> parent = nullptr, string name = "Global", int level = 0, int mem_start = 0x1000)
        : parent(parent), scope_name(name), scope_level(level), mem_offset(mem_start) {}

    bool insert(const string& name, const string& type, const string& scope_type, int line, string init_val = "NULL") {
        if (table.find(name) != table.end()) return false; 
        
        int byte_size = 0;
        if (type == "int") byte_size = 4;
        else if (type == "float") byte_size = 8;
        else if (type == "bool") byte_size = 1;

        stringstream hex_mem;
        hex_mem << "0x" << hex << uppercase << mem_offset;

        table[name] = {name, type, scope_type, hex_mem.str(), byte_size, line, init_val};
        mem_offset += byte_size; 
        return true;
    }

    SymbolInfo* lookup(const string& name) {
        auto it = table.find(name);
        if (it != table.end()) return &(it->second);
        if (parent) return parent->lookup(name);
        return nullptr;
    }

    void update_value(const string& name, const string& new_val) {
        SymbolInfo* sym = lookup(name);
        if (sym) sym->value = new_val;
    }
};

struct StackTraceRow {
    int step;
    string stack_state;
    string remaining_input;
    string production_action;
};

// ============================================================================
// 3. PARSER ENGINE & INTERMEDIATE CODE GENERATOR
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
    
    vector<shared_ptr<SymbolTable>> all_scopes; 

public:
    shared_ptr<SymbolTable> current_scope;
    vector<StackTraceRow> non_recursive_trace;
    vector<string> syntax_errors;
    vector<string> semantic_errors;
    vector<string> tac_instructions;
    vector<string> recovery_logs;

    MiniCompiler(const vector<Token>& tokens) : tokens(tokens) {
        root_scope = make_shared<SymbolTable>(nullptr, "GLOBAL", 0, 0x1000);
        current_scope = root_scope;
        all_scopes.push_back(root_scope); 
        syncTokens = {";", "}", ")", "$"};
        virtual_stack = {"$", "Program"};
    }

    string new_temp() { return "t" + to_string(temp_counter++); }
    string new_label() { return "L" + to_string(label_counter++); }

    Token peek() { return (pos < tokens.size()) ? tokens[pos] : Token{TokenType::END_OF_FILE, "$", -1, -1}; }

    // FIXED: Prints the stack from bottom ($) to top, exactly like the PDF
    string get_stack_string() {
        string res = "";
        for (const auto& item : virtual_stack) {
            res += item + " ";
        }
        return res;
    }

    void log_trace(string action) {
        string rem = "";
        for (size_t i = pos; i < tokens.size() && i < pos + 4; i++) rem += tokens[i].value + " ";
        non_recursive_trace.push_back({trace_step_counter++, get_stack_string(), rem + "...", action});
    }

    bool phraseLevelRecovery(string expected, Token found) {
        recovery_logs.push_back("[RECOVERY] Expected '" + expected + "', Found '" + found.value + "' at line " + to_string(found.line));
        if (expected == ";") { recovery_logs.push_back("  [+] Inserted virtual ';'"); return true; }
        if (expected == ")") { recovery_logs.push_back("  [+] Inserted virtual ')'"); return true; }
        return false; 
    }

    void panicModeRecovery(Token currentInput) {
        if (pos >= tokens.size()) return;

        Token initial_check = peek();
        if (syncTokens.find(initial_check.value) != syncTokens.end()) {
            recovery_logs.push_back("  [*] Trapped on boundary delimiter. Flushing target token '" + initial_check.value + "'");
            pos++;
            return;
        }

        while (pos < tokens.size()) {
            Token t = peek();
            if (syncTokens.find(t.value) != syncTokens.end()) {
                recovery_logs.push_back("  [*] Panic Mode synced successfully. Clearing delimiter '" + t.value + "'");
                pos++; 
                break;
            }
            recovery_logs.push_back("  [-] Discarding token '" + t.value + "'");
            pos++;
        }
    }

    Token consume(TokenType expected_type, const string& expected_val = "") {
        Token tok = peek();
        if (tok.type != expected_type || (!expected_val.empty() && tok.value != expected_val)) {
            errorCount++;
            string expected_str = expected_val.empty() ? "Token" : expected_val;
            syntax_errors.push_back("Syntax Error at line " + to_string(tok.line) + ": Expected '" + expected_str + "' found '" + tok.value + "'");
            if (!phraseLevelRecovery(expected_str, tok)) panicModeRecovery(tok);
            return {TokenType::END_OF_FILE, "$", -1, -1};
        }
        log_trace("Match '" + tok.value + "'");
        if (!virtual_stack.empty() && virtual_stack.back() == expected_val) virtual_stack.pop_back();
        pos++;
        return tok;
    }

    void compile() {
        log_trace("Output Program -> StmtList");
        virtual_stack.pop_back(); virtual_stack.push_back("StmtList");
        while (peek().type != TokenType::END_OF_FILE) statement();
        log_trace("Match '$'");
    }

    void statement() {
        Token tok = peek();
        if (tok.type == TokenType::KEYWORD && (tok.value == "int" || tok.value == "float" || tok.value == "bool")) {
            log_trace("Output StmtList -> DeclStmt StmtList"); declaration_statement();
        } else if (tok.type == TokenType::ID) {
            log_trace("Output StmtList -> AssignStmt StmtList"); assignment_statement();
        } else if (tok.type == TokenType::KEYWORD && tok.value == "if") {
            log_trace("Output StmtList -> IfStmt StmtList"); if_statement();
        } else if (tok.type == TokenType::KEYWORD && tok.value == "while") {
            log_trace("Output StmtList -> WhileStmt StmtList"); while_statement();
        } else if (tok.type == TokenType::KEYWORD && tok.value == "for") {
            log_trace("Output StmtList -> ForStmt StmtList"); for_statement();
        } else if (tok.type == TokenType::KEYWORD && tok.value == "input") {
            log_trace("Output StmtList -> InputStmt StmtList"); input_statement();
        } else if (tok.type == TokenType::KEYWORD && tok.value == "output") {
            log_trace("Output StmtList -> OutputStmt StmtList"); output_statement();
        } else if (tok.type == TokenType::LBRACE) { 
            log_trace("Output StmtList -> Block StmtList"); 
            current_scope = make_shared<SymbolTable>(current_scope, "anonymous-block", current_scope->scope_level + 1, current_scope->mem_offset + 0x100);
            all_scopes.push_back(current_scope); 
            block(); 
            current_scope = current_scope->parent;
        } else {
            errorCount++; 
            syntax_errors.push_back("Syntax Error: Unrecognized statement layer configuration at line " + to_string(tok.line) + " context text '" + tok.value + "'"); 
            panicModeRecovery(tok);
        }
    }

    void declaration_statement() {
        Token type_tok = peek(); pos++; log_trace("Match '" + type_tok.value + "'");
        Token id_tok = consume(TokenType::ID);
        if (id_tok.type != TokenType::END_OF_FILE) {
            string scope_type = (current_scope->scope_level == 0) ? "global" : "local";
            bool unique = current_scope->insert(id_tok.value, type_tok.value, scope_type, id_tok.line);
            if (!unique) semantic_errors.push_back("Semantic Error: Variable '" + id_tok.value + "' redeclared.");
        }
        consume(TokenType::SEMI, ";");
    }

    void assignment_statement() {
        Token id_tok = consume(TokenType::ID);
        consume(TokenType::ASSIGN, "=");
        SymbolInfo* var_symbol = current_scope->lookup(id_tok.value);
        if (id_tok.type != TokenType::END_OF_FILE && !var_symbol) {
            semantic_errors.push_back("Semantic Error at line " + to_string(id_tok.line) + ": Variable undeclared.");
        }
        auto expr_res = expression();
        consume(TokenType::SEMI, ";");
        if (var_symbol && !expr_res.first.empty()) {
            if (var_symbol->type != expr_res.first && expr_res.first != "unknown") semantic_errors.push_back("Semantic Error: Type mismatch.");
            current_scope->update_value(id_tok.value, expr_res.second);
        }
        if (id_tok.type != TokenType::END_OF_FILE && !expr_res.second.empty()) tac_instructions.push_back(id_tok.value + " = " + expr_res.second);
    }

    void input_statement() {
        consume(TokenType::KEYWORD, "input"); consume(TokenType::LPAREN, "(");
        Token id_tok = consume(TokenType::ID);
        if (id_tok.type != TokenType::END_OF_FILE) {
            SymbolInfo* target = current_scope->lookup(id_tok.value);
            if (!target) semantic_errors.push_back("Semantic Error: Variable '" + id_tok.value + "' undeclared in input operation.");
        }
        consume(TokenType::RPAREN, ")"); consume(TokenType::SEMI, ";");
        if (id_tok.type != TokenType::END_OF_FILE) tac_instructions.push_back("read " + id_tok.value);
    }

    void output_statement() {
        consume(TokenType::KEYWORD, "output"); consume(TokenType::LPAREN, "("); auto expr_res = expression(); consume(TokenType::RPAREN, ")"); consume(TokenType::SEMI, ";");
        if (!expr_res.second.empty()) { tac_instructions.push_back("param " + expr_res.second); tac_instructions.push_back("call output, 1"); }
    }

    void if_statement() {
        consume(TokenType::KEYWORD, "if"); consume(TokenType::LPAREN, "("); auto expr_res = expression(); consume(TokenType::RPAREN, ")");
        string l_true = new_label(), l_false = new_label(), l_end = new_label();
        if (!expr_res.second.empty()) {
            tac_instructions.push_back("if " + expr_res.second + " goto " + l_true);
            tac_instructions.push_back("goto " + l_false); tac_instructions.push_back(l_true + ":");
        }
        current_scope = make_shared<SymbolTable>(current_scope, "if-block", current_scope->scope_level + 1, current_scope->mem_offset + 0x100);
        all_scopes.push_back(current_scope);
        block(); current_scope = current_scope->parent;
        tac_instructions.push_back("goto " + l_end); tac_instructions.push_back(l_false + ":");
        if (peek().type == TokenType::KEYWORD && peek().value == "else") {
            consume(TokenType::KEYWORD, "else");
            current_scope = make_shared<SymbolTable>(current_scope, "else-block", current_scope->scope_level + 1, current_scope->mem_offset + 0x200);
            all_scopes.push_back(current_scope);
            block(); current_scope = current_scope->parent;
        }
        tac_instructions.push_back(l_end + ":");
    }

    void while_statement() {
        consume(TokenType::KEYWORD, "while");
        string l_start = new_label(), l_body = new_label(), l_end = new_label();
        tac_instructions.push_back(l_start + ":");
        consume(TokenType::LPAREN, "("); auto expr_res = expression(); consume(TokenType::RPAREN, ")");
        if (!expr_res.second.empty()) {
            tac_instructions.push_back("if " + expr_res.second + " goto " + l_body);
            tac_instructions.push_back("goto " + l_end); tac_instructions.push_back(l_body + ":");
        }
        current_scope = make_shared<SymbolTable>(current_scope, "while-block", current_scope->scope_level + 1, current_scope->mem_offset + 0x100);
        all_scopes.push_back(current_scope);
        block(); current_scope = current_scope->parent;
        tac_instructions.push_back("goto " + l_start); tac_instructions.push_back(l_end + ":");
    }

    void for_statement() {
        consume(TokenType::KEYWORD, "for"); consume(TokenType::LPAREN, "(");
        
        Token id_init = consume(TokenType::ID); consume(TokenType::ASSIGN, "=");
        auto expr_init = expression(); consume(TokenType::SEMI, ";");
        if (!id_init.value.empty() && !expr_init.second.empty()) tac_instructions.push_back(id_init.value + " = " + expr_init.second);

        string l_start = new_label(), l_body = new_label(), l_inc = new_label(), l_end = new_label();
        tac_instructions.push_back(l_start + ":");

        auto expr_cond = expression(); consume(TokenType::SEMI, ";");
        if (!expr_cond.second.empty()) {
            tac_instructions.push_back("if " + expr_cond.second + " goto " + l_body);
            tac_instructions.push_back("goto " + l_end);
        }

        Token id_upd = consume(TokenType::ID); consume(TokenType::ASSIGN, "=");
        auto expr_upd = expression(); consume(TokenType::RPAREN, ")");

        tac_instructions.push_back(l_body + ":");
        current_scope = make_shared<SymbolTable>(current_scope, "for-block", current_scope->scope_level + 1, current_scope->mem_offset + 0x100);
        all_scopes.push_back(current_scope);
        block(); current_scope = current_scope->parent;

        tac_instructions.push_back(l_inc + ":");
        if (!id_upd.value.empty() && !expr_upd.second.empty()) tac_instructions.push_back(id_upd.value + " = " + expr_upd.second);
        tac_instructions.push_back("goto " + l_start);
        tac_instructions.push_back(l_end + ":");
    }

    void block() {
        consume(TokenType::LBRACE, "{");
        while (peek().type != TokenType::RBRACE && peek().type != TokenType::END_OF_FILE) statement();
        consume(TokenType::RBRACE, "}");
    }

    pair<string, string> expression() {
        auto left_res = term(); Token tok = peek();
        if (tok.type == TokenType::RELOP || tok.type == TokenType::OP) {
            Token op_tok = peek(); pos++; log_trace("Match '" + op_tok.value + "'");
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
            pos++; log_trace("Match '" + tok.value + "'");
            
            if (peek().type == TokenType::LPAREN) {
                consume(TokenType::LPAREN, "(");
                string arg_val = "";
                if (peek().type != TokenType::RPAREN) { auto arg_expr = expression(); arg_val = arg_expr.second; }
                consume(TokenType::RPAREN, ")");
                string t_func = new_temp();
                if (!arg_val.empty()) tac_instructions.push_back("param " + arg_val);
                tac_instructions.push_back(t_func + " = call " + tok.value);
                return {"int", t_func}; 
            }

            SymbolInfo* target = current_scope->lookup(tok.value);
            if (!target) { semantic_errors.push_back("Semantic Error: Variable '" + tok.value + "' undeclared."); return {"unknown", tok.value}; }
            return {target->type, tok.value};
        }
        
        errorCount++;
        syntax_errors.push_back("Syntax Error at line " + to_string(tok.line) + ": Missing expected operand before token '" + tok.value + "'");
        if (!phraseLevelRecovery("Operand", tok)) panicModeRecovery(tok);
        return {"", ""};
    }

    void dump_all_symbol_tables(ostream& out) {
        for (auto it = all_scopes.rbegin(); it != all_scopes.rend(); ++it) {
            auto scope = *it;
            if (scope->table.empty()) continue; 
            
            out << "--------------------------------------------------------------------------------------\n";
            out << " " << scope->scope_name << " SCOPE (Level " << scope->scope_level << ")\n";
            out << "--------------------------------------------------------------------------------------\n";
            out << left << setw(15) << "Name" << setw(10) << "Type" << setw(10) << "Line" << setw(15) << "Memory" << setw(10) << "Size" << setw(10) << "Scope" << setw(15) << "Value" << "\n";
            out << "--------------------------------------------------------------------------------------\n";
            for (const auto& [name, sym] : scope->table) {
                out << left << setw(15) << sym.name << setw(10) << sym.type << setw(10) << sym.lineNumber << setw(15) << sym.memoryLocation << setw(10) << sym.size << setw(10) << sym.scope << setw(15) << sym.value << "\n";
            }
            out << "\n";
        }
    }

    void write_report(const string& out_filename, const vector<string>& lex_errors) {
        ofstream out(out_filename);
        if (!out.is_open()) return;

        out << "=========================================================\n";
        out << "            COMPILER EXECUTION PIPELINE WORKLOG          \n";
        out << "=========================================================\n\n";

        out << "--- PHASE 1: LEXICAL ANALYSIS (TOKENS GENERATED) ---\n";
        for (const auto& tok : tokens) out << "  Token(" << left << setw(10) << tok.type_to_string() << ", '" << setw(8) << tok.value << "')\n";

        out << "\n--- PHASE 2A: LL(1) PREDICTIVE PARSING TABLE MATRIX ---\n";
        out << "-----------------------------------------------------------------------------------------------------\n";
        out << left << setw(14) << "| Non-Term" << setw(14) << "| type" << setw(12) << "| id" << setw(10) << "| =" << setw(10) << "| if" << setw(12) << "| while" << setw(10) << "| for" << setw(12) << "| input" << "|\n";
        out << "-----------------------------------------------------------------------------------------------------\n";
        out << left << setw(14) << "| Program"  << setw(14) << "| StmtList" << setw(12) << "| StmtList" << setw(10) << "| -" << setw(10) << "| StmtList" << setw(12) << "| StmtList" << setw(10) << "| StmtList" << setw(12) << "| StmtList" << "|\n";
        out << left << setw(14) << "| StmtList" << setw(14) << "| Stmt S_L" << setw(12) << "| Stmt S_L" << setw(10) << "| -" << setw(10) << "| Stmt S_L" << setw(12) << "| Stmt S_L" << setw(10) << "| Stmt S_L" << setw(12) << "| Stmt S_L" << "|\n";
        out << "-----------------------------------------------------------------------------------------------------\n";

        // FIXED PHASE 2B: Formatting matches the PDF table style exactly
        out << "\n--- PHASE 2B: PREDICTIVE PARSER EXECUTION TRACE (STACK TRACKING) ---\n";
        out << "---------------------------------------------------------------------------------\n";
        out << left << setw(6) << "Step" 
            << "| " << setw(28) << "Stack" 
            << "| " << setw(22) << "Input" 
            << "| " << "Action\n";
        out << "---------------------------------------------------------------------------------\n";
        
        for (const auto& row : non_recursive_trace) {
            string stack_str = row.stack_state.length() > 26 ? row.stack_state.substr(0, 23) + "..." : row.stack_state;
            string input_str = row.remaining_input.length() > 20 ? row.remaining_input.substr(0, 17) + "..." : row.remaining_input;
            
            out << left << setw(6) << row.step 
                << "| " << setw(28) << stack_str 
                << "| " << setw(22) << input_str 
                << "| " << row.production_action << "\n";
        }
        out << "---------------------------------------------------------------------------------\n";

        out << "\n--- PHASE 3: SYMBOL TABLE WITH SCOPE MANAGEMENT ---\n";
        dump_all_symbol_tables(out); 

        out << "\n--- PHASE 4: INTERMEDIATE CODE GENERATION (TAC) ---\n";
        if (syntax_errors.empty() && lex_errors.empty()) {
            for (const auto& instr : tac_instructions) out << "  " << instr << "\n";
        } else {
            out << "  [TAC Suppressed]: Build blocked until current structural code violations are resolved.\n";
        }

        out << "\n=========================================================\n";
        out << "             ADVANCED ERROR RECOVERY TRACE DIAGRAM        \n";
        out << "=========================================================\n";
        if (recovery_logs.empty()) out << "  0 Pipeline structural compilation faults recorded.\n";
        else for (const auto& log : recovery_logs) out << "  " << log << "\n";

        out << "\n--- COMPILER DIAGNOSTIC SUMMARY LOG ---\n";
        out << "  Total Structural Faults Tracked: " << errorCount << "\n";
        for (auto& err : lex_errors) out << "  * " << err << "\n";
        for (auto& err : syntax_errors) out << "  * " << err << "\n";
        for (auto& err : semantic_errors) out << "  * " << err << "\n";
        out.close();
    }
};

// ============================================================================
// 4. MAIN PIPELINE EXECUTION
// ============================================================================
void process_file(const string& in_filename, const string& out_filename) {
    ifstream infile(in_filename);
    if (!infile.is_open()) {
        cerr << "Error: Target reference file '" << in_filename << "' is unavailable.\n";
        return;
    }
    string source_code((istreambuf_iterator<char>(infile)), istreambuf_iterator<char>());
    infile.close();

    cout << "Processing '" << in_filename << "'... ";
    Lexer lexer(source_code);
    auto [tokens, lex_errors] = lexer.tokenize();

    MiniCompiler compiler(tokens);
    compiler.compile();
    compiler.write_report(out_filename, lex_errors);
    cout << "Log exported successfully to '" << out_filename << "'.\n";
}

int main() {
    cout << "\n=========================================================\n";
    cout << "         Mini COMPILER AUTOMATION TOOL            \n";
    cout << "=========================================================\n";
    process_file("input1.txt", "output1.txt");
    process_file("input2.txt", "output2.txt");
    cout << "\n[Pipeline Sequence Finished Safely]\n";
    return 0;
}
