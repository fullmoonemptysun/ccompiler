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
int mem[1000];
int next_available = 0;
std::vector<int> inputs;
int next_input = 0;
InstructionNode *head = nullptr; // First instruction
InstructionNode *tail = nullptr; // Last instruction

void append_instruction(InstructionNode *node)
{
        node->next = nullptr; // Always terminate the list
        if (!head)
        {
                head = node;
                tail = node;
        }
        else
        {
                tail->next = node;
                tail = node;
        }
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

// flag i means give index in MEM for var
// flag d means variable declaration
int parseId(string flag)

{
        Token t = lexer.peek(1); // grab the ID
        int result = -1;

        if (flag == "d")
        {
                if (memmapping.find(t.lexeme) == memmapping.end())
                {
                        memmapping[t.lexeme] = next_available;

                        next_available++;
                }
        }

        else if (flag == "i")
        {

                if (memmapping.find(t.lexeme) != memmapping.end())
                {
                        result = memmapping[t.lexeme];
                }
        }

        expect(ID);

        return result;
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

// flag l means final list of input nums
// flag i means needs spot in MEM
int parseNum(string flag)
{
        int index = -1;
        if (flag == "l")
        {       
                // cout << "B1" << endl;
                Token t = lexer.peek(1); // grab the NUM
                inputs.push_back(stoi(t.lexeme));
        }

        else if (flag == "i")
        {
                // cout << "B2" << endl;
                Token t = lexer.peek(1);
                if (memmapping.find(t.lexeme) == memmapping.end())
                {
                        memmapping[t.lexeme] = next_available;
                        mem[next_available] = stoi(t.lexeme);
                        index = next_available;
                        next_available++;
                }

                else
                {
                        index = memmapping[t.lexeme];
                }
        }

        expect(NUM);
        return index;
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

// returns index of whatever primary was parsed
int parse_primary()
{
        int i = -1;
        if (lexer.peek(1).token_type == ID)
        {
                i = parseId("i");
        }
        else
        {
                i = parseNum("i");
        }

        return i;
}

ArithmeticOperatorType parse_op()
{
        Token t = lexer.peek(1);
        switch (t.token_type)
        {
        case PLUS:
                expect(PLUS);
                return OPERATOR_PLUS;
                break;
        case MINUS:
                expect(MINUS);
                return OPERATOR_MINUS;
                break;
        case MULT:
                expect(MULT);
                return OPERATOR_MULT;
                break;
        case DIV:
                expect(DIV);
                return OPERATOR_DIV;
                break;
        default:
                syntax_error();
                return OPERATOR_NONE;
                break;
        }
}

ConditionalOperatorType parse_relop()
{
        Token t = lexer.peek(1);
        switch (t.token_type)
        {
        case GREATER:
                expect(GREATER);
                return CONDITION_GREATER;
                
        case LESS:
                expect(LESS);
                return CONDITION_LESS;
        case NOTEQUAL:
                expect(NOTEQUAL);
                return CONDITION_NOTEQUAL;
        default:
                syntax_error();
                return CONDITION_GREATER;
        }
}

// flag a means assignment expression (rhs)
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

//complete
void parse_assign_stmt()
{
        InstructionNode *assignNode = new InstructionNode;
        assignNode->type = ASSIGN;

        int i = parseId("i");

        assignNode->assign_inst.left_hand_side_index = i;
        expect(EQUAL);
        if (isPrimary(lexer.peek(1)) && isOp(lexer.peek(2)))
        {
                int op1 = parse_primary();
                ArithmeticOperatorType op = parse_op();
                int op2 = parse_primary();

                assignNode->assign_inst.op = op;
                assignNode->assign_inst.operand1_index=op1;
                assignNode->assign_inst.operand2_index=op2;
        }
        else
        {
                int op1 = parse_primary();
                assignNode->assign_inst.op = OPERATOR_NONE;
                assignNode->assign_inst.operand1_index = op1;
        }
        expect(SEMICOLON);
        append_instruction(assignNode);
}

//complete
void parse_output_stmt()
{
        expect(OUTPUT);
        int index = parseId("i");
        expect(SEMICOLON);

        InstructionNode *node = new InstructionNode;
        node->type = OUT;
        node->output_inst.var_index = index;
        append_instruction(node);
}

//complete
void parse_input_stmt()
{

        expect(INPUT);
        int index = parseId("i");
        expect(SEMICOLON);

        InstructionNode *node = new InstructionNode;
        node->type = IN;
        node->input_inst.var_index = index;
        append_instruction(node);
}


//complete
void parse_while_stmt()
{

        InstructionNode* whileNode = new InstructionNode;
        whileNode->type = CJMP;
        InstructionNode* falseNode = new InstructionNode;
        InstructionNode* loopNode = new InstructionNode;
        // InstructionNode* trueNode = new InstructionNode;
        // trueNode -> type = NOOP;
        falseNode->type = NOOP;
        loopNode->type = JMP;
        loopNode->jmp_inst.target = whileNode;


        expect(WHILE);

        //parse_condition();
        int op1 = parse_primary();
        ConditionalOperatorType op = parse_relop();
        int op2 = parse_primary();

        whileNode->cjmp_inst.condition_op = op;
        whileNode->cjmp_inst.operand1_index = op1;
        whileNode->cjmp_inst.operand2_index = op2;
        whileNode->cjmp_inst.target = falseNode;
        append_instruction(whileNode);
        // append_instruction(trueNode)
        parse_body();
        append_instruction(loopNode);
        append_instruction(falseNode);
}

//complete
void parse_if_stmt()
{       
        InstructionNode* ifNode = new InstructionNode;
        ifNode->type = CJMP;
        InstructionNode * falseNode = new InstructionNode;
        falseNode->type = NOOP;
        falseNode->next = nullptr;
        expect(IF);
        //parse_condition();
        int op1 = parse_primary();
        ConditionalOperatorType op = parse_relop();
        int op2 = parse_primary();

        ifNode->cjmp_inst.condition_op = op;
        ifNode->cjmp_inst.operand1_index = op1;
        ifNode->cjmp_inst.operand2_index = op2;
        ifNode->cjmp_inst.target = falseNode;
        append_instruction(ifNode);
        parse_body();
        append_instruction(falseNode);
        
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

        InstructionNode* forNode = new InstructionNode;
        forNode->type = CJMP;
        InstructionNode* loopNode = new InstructionNode;
        loopNode->type = JMP;
        loopNode->jmp_inst.target = forNode;
        InstructionNode* forBreak = new InstructionNode;
        forBreak->type = NOOP;
        

        expect(FOR);
        expect(LPAREN);
        parse_assign_stmt();
        int op1 = parse_primary();
        ConditionalOperatorType op = parse_relop();
        int op2 = parse_primary();
        forNode->cjmp_inst.operand1_index = op1;
        forNode->cjmp_inst.condition_op = op;
        forNode->cjmp_inst.operand2_index = op2;
        forNode->cjmp_inst.target = forBreak;

        append_instruction(forNode);
        expect(SEMICOLON);

        //assignstmt
        InstructionNode *forAssignNode = new InstructionNode;
        forAssignNode->type = ASSIGN;

        int i = parseId("i");

        forAssignNode->assign_inst.left_hand_side_index = i;
        expect(EQUAL);
        if (isPrimary(lexer.peek(1)) && isOp(lexer.peek(2)))
        {
                int op1 = parse_primary();
                ArithmeticOperatorType op = parse_op();
                int op2 = parse_primary();

                forAssignNode->assign_inst.op = op;
                forAssignNode->assign_inst.operand1_index=op1;
                forAssignNode->assign_inst.operand2_index=op2;
        }
        else
        {
                int op1 = parse_primary();
                forAssignNode->assign_inst.op = OPERATOR_NONE;
                forAssignNode->assign_inst.operand1_index = op1;
        }


        expect(SEMICOLON);
        expect(RPAREN);
        parse_body();
        append_instruction(forAssignNode);
        append_instruction(loopNode);
        append_instruction(forBreak);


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
        if(!(lexer.peek(1).token_type == RBRACE)){
                parse_stmt_list();
        }

        expect(RBRACE);

}

void parse_inputs()
{       if(lexer.peek(1).token_type != END_OF_FILE){
                parse_num_list("l");
        }
}

void parse_program()
{
        parse_var_section();
        parse_body();
        parse_inputs();

        // cout << "PARSING COMPLETE" << endl;
}

// int main(int argc, char const *argv[])
// {
//         parse_program();
//         cout << "PARSING COMPLETE" << endl;
//         // --- TEST PRINT LOOP ---
//         cout << "\n--- Debug: Memory Mapping ---\n";
//         for (const auto &entry : memmapping)
//         {
//                 cout << "Variable: " << entry.first << " -> Index:" << entry.second << "\n";
//         }

//         cout << "\n--- Debug: Inputs Collected ---\n";
//         for (size_t i = 0; i < inputs.size(); ++i)
//         {
//                 cout << "Input[" << i << "]: " << inputs[i] << "\n";
//         }

//         InstructionNode *current = head;
//         while (current != nullptr)
//         {
//                 // Example: print the instruction type (assuming there's a 'type' field)
//                 std::cout << "Instruction type: " << current->type << std::endl;

//                 // If you want, print more fields depending on the instruction type
//                 // e.g., for input instructions:
//                 // if (current->type == INPUT) {
//                 //     std::cout << "Input var index: " << current->input_inst.var_index << std::endl;
//                 // }

//                 current = current->next;
//         }

//         // ------------------------

//         return 0;
// }


struct InstructionNode *parse_generate_intermediate_representation()
{
        parse_program();
        return head;
}
