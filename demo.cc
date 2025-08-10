#include <cstdlib>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <ctype.h>
#include <string.h>
// #include "compiler.h"
#include <unordered_map>
#include <iostream>
#include "lexer.h"
#include "string"

using namespace std;
LexicalAnalyzer lexer;

unordered_map<string, int> memmapping; //map IDs to memory location

struct InstructionNode * parse_generate_intermediate_representation()
{


}

void parse_body();



//---------------PARSER----------------

void syntax_error()
{
        cout << "SYNTAX ERROR !!!" << endl;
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



void parseId(){
        expect(ID);
}

void parse_idList(){
        parseId();
        if(lexer.peek(1).token_type == COMMA){
                expect(COMMA);
                parse_idList();
        }
}

void parseNum(){
        expect(NUM);
}

void parse_num_list(){
        parseNum();
        if(lexer.peek(1).token_type == NUM){
                parse_num_list();
        }
}


//-------CHECKS FOR TOKEN TYPES------
bool isPrimary(Token t){
        if(t.token_type == ID || t.token_type == NUM){
                return true;
        }

      
        return false;
}
bool isOp(Token t){
        if(t.token_type == PLUS | t.token_type == MINUS | t.token_type == MULT | t.token_type==DIV){
                return true;
        }

        return false;
}



//
void parse_var_section(){
        parse_idList();
        expect(SEMICOLON);
}

void parse_primary(){
        if(lexer.peek(1).token_type == ID){
                expect(ID);
        }

        else{
                expect(NUM);
        }
}

void parse_op(){
        Token t = lexer.peek(1);

        switch(t.token_type){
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
void parse_relop(){
        Token t = lexer.peek(1);

        switch(t.token_type){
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
void parse_expr(){
        parse_primary();
        parse_op();
        parse_primary();
};

void parse_condition(){
        parse_primary();
        parse_relop();
        parse_primary();
}

void parse_case(){
        expect(CASE);
        expect(NUM);
        expect(COLON);
        parse_body();
}

void parse_def_case(){
        expect(DEFAULT);
        expect(COLON);
        parse_body();
}

void parse_case_list(){
       parse_case();
       if(lexer.peek(1).token_type==CASE){
                parse_case_list();
       } 
}

//---------STATEMENT TYPES-----------
void parse_assign_stmt(){
        expect(ID);
        expect(EQUAL);

        if(isPrimary(lexer.peek(1)) && isOp(lexer.peek(2))){
                parse_expr();
        }


        else{
                parse_primary();
        }

        expect(SEMICOLON);


}

void parse_output_stmt(){
        expect(OUTPUT);
        expect(ID);
        expect(SEMICOLON);
}

void parse_input_stmt(){
        expect(INPUT);
        expect(ID);
        expect(SEMICOLON);
}

void parse_while_stmt(){
        expect(WHILE);
        parse_condition();
        parse_body();
}

void parse_if_stmt(){
        expect(IF);
        parse_condition();
        parse_body();
}

void parse_switch_stmt(){
        expect(SWITCH);
        expect(ID);
        expect(LBRACE);
        parse_case_list();
        if(lexer.peek(1).token_type == DEFAULT){
                parse_def_case();
        }

        expect(RBRACE);
}

void parse_for_stmt(){
        expect(FOR);
        expect(LPAREN);
        parse_assign_stmt();
        parse_condition();
        expect(SEMICOLON);
        parse_assign_stmt();
        expect(RPAREN);
        parse_body();
}
//-----------------------------------

void parse_stmt(){
        Token t = lexer.peek(1);
        Token tnext = lexer.peek(2);

        switch(t.token_type){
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
                default:
                        syntax_error();


        }
}

void parse_stmt_list(){
        parse_stmt();
        Token t = lexer.peek(1);
        Token tnext = lexer.peek(2);
        TokenType ttype = t.token_type;
        TokenType ttypenext = tnext.token_type;
        if((ttype == ID && ttypenext == EQUAL) || ttype == OUTPUT || ttype == INPUT || ttype == FOR || ttype == WHILE || ttype == SWITCH){
                parse_stmt_list();
        }
}

void parse_body(){
        expect(LBRACE);
        parse_stmt_list();
        expect(RBRACE);

}

void parse_inputs(){
        parse_num_list();
}




void parse_program(){
        parse_var_section();
        parse_body();
        parse_inputs();
}


int main(int argc, char const *argv[])
{
        parse_program();
        return 0;
}

