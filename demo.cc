#include <cstdlib>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <ctype.h>
#include <string>
#include <unordered_map>
#include <iostream>
#include "lexer.h"
#include "compiler.h"

using namespace std;
LexicalAnalyzer lexer;

unordered_map<string, int> memmapping; // map IDs to memory location

int nextMem = 0;
int nextInput = 0; //tracks the next value to be used in input
vector<int> inputList;

struct InstructionNode *parse_generate_intermediate_representation()
{
}

void parse_body();

//---------------PARSER----------------

void syntax_error()
{
        cout << "[ERROR] SYNTAX ERROR !!!" << endl;
        exit(1);
}

void expect(TokenType ttype)
{
        Token t = lexer.GetToken();
        if (t.token_type != ttype)
        {
                syntax_error();
        }
}

void parseId(string flag)
{
        Token t = lexer.peek(1); // grab the ID

        if (flag == "d")
        {
                if (memmapping.find(t.lexeme) == memmapping.end())
                {
                        memmapping[t.lexeme] = nextMem;

                        nextMem++;
                }
        }

        else if(flag == "i"){
                mem[memmapping[t.lexeme]] = inputList[nextInput];
                nextInput++;
        }

        expect(ID);
}

void parse_idList(string flag)
{
        parseId(flag);
        if (lexer.peek(1).token_type == COMMA)
        {
                expect(COMMA);
                parse_idList(flag);
        }

}

void parseNum(string flag)
{       
        if(flag == "i"){
                Token t = lexer.peek(1); //grab the NUM
                inputList.push_back(stoi(t.lexeme));
        }
        expect(NUM);
}

void parse_num_list(string flag)
{
        parseNum(flag);
        if (lexer.peek(1).token_type == NUM)
        {
                parse_num_list(flag);
        }
}

bool isPrimary(Token t)
{
        return (t.token_type == ID || t.token_type == NUM);
}

bool isOp(Token t)
{
        return (t.token_type == PLUS || t.token_type == MINUS || t.token_type == MULT || t.token_type == DIV);
}

void parse_var_section()
{
        parse_idList("d");
        expect(SEMICOLON);
}

void parse_primary()
{
        if (lexer.peek(1).token_type == ID)
        {
                parseId("");
        }
        else
        {
                expect(NUM);
        }
}

void parse_op()
{
        Token t = lexer.peek(1);
        switch (t.token_type)
        {
        case PLUS:
                expect(PLUS);
                break;
        case MINUS:
                expect(MINUS);
                break;
        case MULT:
                expect(MULT);
                break;
        case DIV:
                expect(DIV);
                break;
        default:
                syntax_error();
        }
}

void parse_relop()
{
        Token t = lexer.peek(1);
        switch (t.token_type)
        {
        case GREATER:
                expect(GREATER);
                break;
        case LESS:
                expect(LESS);
                break;
        case NOTEQUAL:
                expect(NOTEQUAL);
                break;
        default:
                syntax_error();
        }
}

void parse_expr()
{
        parse_primary();
        parse_op();
        parse_primary();
}

void parse_condition()
{
        parse_primary();
        parse_relop();
        parse_primary();
}

void parse_case()
{
        expect(CASE);
        expect(NUM);
        expect(COLON);
        parse_body();
}

void parse_def_case()
{
        expect(DEFAULT);
        expect(COLON);
        parse_body();
}

void parse_case_list()
{
        parse_case();
        if (lexer.peek(1).token_type == CASE)
        {
                parse_case_list();
        }
}

void parse_assign_stmt()
{
        parseId("a");
        expect(EQUAL);
        if (isPrimary(lexer.peek(1)) && isOp(lexer.peek(2)))
        {
                parse_expr();
        }
        else
        {
                parse_primary();
        }
        expect(SEMICOLON);
}

void parse_output_stmt()
{
        expect(OUTPUT);
        expect(ID);
        expect(SEMICOLON);
}

void parse_input_stmt()
{
        expect(INPUT);
        parseId("i");
        expect(SEMICOLON);
}

void parse_while_stmt()
{
        expect(WHILE);
        parse_condition();
        parse_body();
}

void parse_if_stmt()
{
        expect(IF);
        parse_condition();
        parse_body();
}

void parse_switch_stmt()
{
        expect(SWITCH);
        parseId("s");
        expect(LBRACE);
        parse_case_list();
        if (lexer.peek(1).token_type == DEFAULT)
        {
                parse_def_case();
        }
        expect(RBRACE);
}

void parse_for_stmt()
{
        expect(FOR);
        expect(LPAREN);
        parse_assign_stmt();
        parse_condition();
        expect(SEMICOLON);
        parse_assign_stmt();
        expect(RPAREN);
        parse_body();
}

void parse_stmt()
{
        Token t = lexer.peek(1);
        switch (t.token_type)
        {
        case ID:
                parse_assign_stmt();
                break;
        case OUTPUT:
                parse_output_stmt();
                break;
        case INPUT:
                parse_input_stmt();
                break;
        case WHILE:
                parse_while_stmt();
                break;
        case FOR:
                parse_for_stmt();
                break;
        case SWITCH:
                parse_switch_stmt();
                break;
        case IF:
                parse_if_stmt();
                break;
        default:
                syntax_error();
        }
}

void parse_stmt_list()
{
        parse_stmt();
        Token t = lexer.peek(1);
        Token tnext = lexer.peek(2);
        if ((t.token_type == ID && tnext.token_type == EQUAL) ||
            t.token_type == OUTPUT || t.token_type == INPUT ||
            t.token_type == FOR || t.token_type == WHILE || t.token_type == IF ||
            t.token_type == SWITCH)
        {
                parse_stmt_list();
        }
}

void parse_body()
{
        expect(LBRACE);
        parse_stmt_list();
        expect(RBRACE);
}

void parse_inputs()
{
        parse_num_list("i");
}

void parse_program()
{
        parse_var_section();
        parse_body();
        parse_inputs();

        cout << "PARSING COMPLETE" << endl;
}

int main(int argc, char const *argv[])
{
        parse_program();


    // --- TEST PRINT LOOP ---
    cout << "\n--- Debug: Memory Mapping ---\n";
    for (const auto &entry : memmapping)
    {
        cout << "Variable: " << entry.first << " -> Index: " << entry.second << "\n";
    }

    cout << "\n--- Debug: Inputs Collected ---\n";
    for (size_t i = 0; i < inputList.size(); ++i)
    {
        cout << "Input[" << i << "]: " << inputList[i] << "\n";
    }
    // ------------------------

    return 0;

}
