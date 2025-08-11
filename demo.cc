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

int zeroIndex;


unordered_map<string, int> memmapping; // map IDs to memory location

struct CASEBLOCK
{
    int indexOp2;
    InstructionNode* block;
};

// Helper to concatenate two linked lists and return head of combined list
InstructionNode *concat(InstructionNode *a, InstructionNode *b)
{
    if (!a)
        return b;
    InstructionNode *temp = a;
    while (temp->next)
        temp = temp->next;
    temp->next = b;
    return a;
}

InstructionNode *parse_body();

void syntax_error()
{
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
        Token t = lexer.peek(1); // grab the NUM
        inputs.push_back(stoi(t.lexeme));
    }
    else if (flag == "i")
    {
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
    case MINUS:
        expect(MINUS);
        return OPERATOR_MINUS;
    case MULT:
        expect(MULT);
        return OPERATOR_MULT;
    case DIV:
        expect(DIV);
        return OPERATOR_DIV;
    default:
        syntax_error();
        return OPERATOR_NONE;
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

CASEBLOCK* parse_case()
{
    expect(CASE);
    int i = parseNum("i");
    expect(COLON);

    CASEBLOCK* caseBlk = new CASEBLOCK;
    caseBlk->indexOp2 = i;

    InstructionNode* caseBody = parse_body();
    caseBlk->block = caseBody;

    return caseBlk;
}

CASEBLOCK* parse_def_case()
{
    expect(DEFAULT);
    expect(COLON);
    CASEBLOCK* caseBlk = new CASEBLOCK;

    InstructionNode* caseBody = parse_body();
    caseBlk->block = caseBody;

    return caseBlk;
}

vector<CASEBLOCK*> parse_case_list()
{
    vector<CASEBLOCK*> cases;

    // Parse the first case in this call
    CASEBLOCK* cb = parse_case();
    cases.push_back(cb);

    // If there’s another case, recurse and append the results
    if (lexer.peek(1).token_type == CASE)
    {
        vector<CASEBLOCK*> moreCases = parse_case_list();
        cases.insert(cases.end(), moreCases.begin(), moreCases.end());
    }
    return cases;
}

InstructionNode *parse_assign_stmt()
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
        assignNode->assign_inst.operand1_index = op1;
        assignNode->assign_inst.operand2_index = op2;
    }
    else
    {
        int op1 = parse_primary();
        assignNode->assign_inst.op = OPERATOR_NONE;
        assignNode->assign_inst.operand1_index = op1;
    }
    expect(SEMICOLON);
    assignNode->next = nullptr;
    return assignNode;
}

InstructionNode *parse_output_stmt()
{
    expect(OUTPUT);
    int index = parseId("i");
    expect(SEMICOLON);

    InstructionNode *node = new InstructionNode;
    node->type = OUT;
    node->output_inst.var_index = index;
    node->next = nullptr;
    return node;
}

InstructionNode *parse_input_stmt()
{
    expect(INPUT);
    int index = parseId("i");
    expect(SEMICOLON);

    InstructionNode *node = new InstructionNode;
    node->type = IN;
    node->input_inst.var_index = index;
    node->next = nullptr;
    return node;
}

InstructionNode *parse_while_stmt()
{
    InstructionNode *whileNode = new InstructionNode;
    whileNode->type = CJMP;
    InstructionNode *falseNode = new InstructionNode;
    InstructionNode *loopNode = new InstructionNode;

    falseNode->type = NOOP;
    falseNode->next = nullptr;

    loopNode->type = JMP;
    loopNode->jmp_inst.target = whileNode;
    loopNode->next = nullptr;

    expect(WHILE);

    int op1 = parse_primary();
    ConditionalOperatorType op = parse_relop();
    int op2 = parse_primary();

    whileNode->cjmp_inst.condition_op = op;
    whileNode->cjmp_inst.operand1_index = op1;
    whileNode->cjmp_inst.operand2_index = op2;
    whileNode->cjmp_inst.target = falseNode;

    InstructionNode *bodyHead = parse_body();

    whileNode->next = bodyHead;

    InstructionNode *tail = bodyHead;
    if (tail)
    {
        while (tail->next)
            tail = tail->next;
        tail->next = loopNode;
    }
    else
    {
        whileNode->next = loopNode;
    }
    loopNode->next = falseNode;

    return whileNode;
}

InstructionNode *parse_if_stmt()
{
    InstructionNode *ifNode = new InstructionNode;
    ifNode->type = CJMP;
    InstructionNode *falseNode = new InstructionNode;
    falseNode->type = NOOP;
    falseNode->next = nullptr;

    expect(IF);

    int op1 = parse_primary();
    ConditionalOperatorType op = parse_relop();
    int op2 = parse_primary();

    ifNode->cjmp_inst.condition_op = op;
    ifNode->cjmp_inst.operand1_index = op1;
    ifNode->cjmp_inst.operand2_index = op2;
    ifNode->cjmp_inst.target = falseNode;

    InstructionNode *bodyHead = parse_body();

    ifNode->next = bodyHead;

    InstructionNode *tail = bodyHead;
    if (tail)
    {
        while (tail->next)
            tail = tail->next;
        tail->next = falseNode;
    }
    else
    {
        ifNode->next = falseNode;
    }

    return ifNode;
}

InstructionNode *parse_switch_stmt()
{
    zeroIndex = next_available;
    mem[zeroIndex] = 0;
    next_available += 1;
    
    vector<CASEBLOCK*> caseBlk;
    InstructionNode* swtchNode = new InstructionNode;
    swtchNode->type = NOOP;
    swtchNode->next = nullptr;
    InstructionNode* switchExit = new InstructionNode;
    switchExit->type = NOOP;
    switchExit->next = nullptr;
    InstructionNode* prev = swtchNode;

    expect(SWITCH);
    int switchOp1 = parseId("i");

    expect(LBRACE);

    caseBlk = parse_case_list();

    for(int i = 0; i < caseBlk.size(); i++)
    {

        int fixedIndex;
        fixedIndex = next_available;
        next_available++;

        InstructionNode* tmpassign = new InstructionNode;
        InstructionNode* tmp = new InstructionNode;
        tmpassign->type = ASSIGN;
        tmpassign->next = tmp;
        tmpassign->assign_inst.left_hand_side_index = fixedIndex;
        tmpassign->assign_inst.op = OPERATOR_MINUS;
        tmpassign->assign_inst.operand1_index=switchOp1;
        tmpassign->assign_inst.operand2_index = caseBlk[i]->indexOp2;


      

        tmp->next = nullptr;

        tmp->type = CJMP;
        tmp->cjmp_inst.condition_op = CONDITION_NOTEQUAL;
        tmp->cjmp_inst.operand1_index = zeroIndex;
        tmp->cjmp_inst.operand2_index = fixedIndex;

        InstructionNode* head = caseBlk[i]->block;
        while (head->next != nullptr)
        {
            head = head->next;
        }

        head->next = switchExit;

        tmp->cjmp_inst.target = caseBlk[i]->block;

        prev->next = tmpassign;
        prev = tmp; 
    }

   
    if (lexer.peek(1).token_type == DEFAULT)
    {
        CASEBLOCK* defCase = parse_def_case();
        prev->next = defCase->block;
        prev = defCase->block;
    }

    InstructionNode* head = prev;
    while (head->next != nullptr)
    {
        head = head->next;
    }
    head->next = switchExit;

    expect(RBRACE);

    return swtchNode;
}

InstructionNode *parse_for_stmt()
{
    InstructionNode *forNode = new InstructionNode;
    forNode->type = CJMP;
    InstructionNode *loopNode = new InstructionNode;
    loopNode->type = JMP;
    InstructionNode *forBreak = new InstructionNode;
    forBreak->type = NOOP;

    expect(FOR);
    expect(LPAREN);

    InstructionNode *initAssignNode = parse_assign_stmt();

    int op1 = parse_primary();
    ConditionalOperatorType op = parse_relop();
    int op2 = parse_primary();

    forNode->cjmp_inst.operand1_index = op1;
    forNode->cjmp_inst.condition_op = op;
    forNode->cjmp_inst.operand2_index = op2;
    forNode->cjmp_inst.target = forBreak;

    expect(SEMICOLON);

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
        forAssignNode->assign_inst.operand1_index = op1;
        forAssignNode->assign_inst.operand2_index = op2;
    }
    else
    {
        int op1 = parse_primary();
        forAssignNode->assign_inst.op = OPERATOR_NONE;
        forAssignNode->assign_inst.operand1_index = op1;
    }

    expect(SEMICOLON);
    expect(RPAREN);

    InstructionNode *bodyHead = parse_body();

    initAssignNode->next = forNode;
    forNode->next = bodyHead;

    InstructionNode *tail = bodyHead;
    if (tail)
    {
        while (tail->next)
            tail = tail->next;
        tail->next = forAssignNode;
    }
    else
    {
        forNode->next = forAssignNode;
    }

    forAssignNode->next = loopNode;

    loopNode->jmp_inst.target = forNode;
    loopNode->next = forBreak;

    forBreak->next = nullptr;

    return initAssignNode;
}

InstructionNode *parse_stmt()
{
    Token t = lexer.peek(1);
    switch (t.token_type)
    {
    case ID:
        return parse_assign_stmt();
    case OUTPUT:
        return parse_output_stmt();
    case INPUT:
        return parse_input_stmt();
    case WHILE:
        return parse_while_stmt();
    case FOR:
        return parse_for_stmt();
    case SWITCH:
        return parse_switch_stmt();
    case IF:
        return parse_if_stmt();
    default:
        syntax_error();
        return nullptr; // to avoid compiler warning
    }
}

InstructionNode *parse_stmt_list()
{
    InstructionNode *head = parse_stmt();
    Token t = lexer.peek(1);
    Token tnext = lexer.peek(2);
    if ((t.token_type == ID && tnext.token_type == EQUAL) ||
        t.token_type == OUTPUT || t.token_type == INPUT ||
        t.token_type == FOR || t.token_type == WHILE || t.token_type == IF ||
        t.token_type == SWITCH)
    {
        InstructionNode *rest = parse_stmt_list();
        head = concat(head, rest);
    }
    return head;
}

InstructionNode *parse_body()
{
    expect(LBRACE);
    InstructionNode *head = nullptr;
    if (!(lexer.peek(1).token_type == RBRACE))
    {
        head = parse_stmt_list();
    }
    else{
        head = new InstructionNode;
        head->type = NOOP;
    }
    expect(RBRACE);
    return head;
}

void parse_inputs()
{
    if (lexer.peek(1).token_type != END_OF_FILE)
    {
        parse_num_list("l");
    }
}

void parse_program()
{
    parse_var_section();
    InstructionNode *bodyHead = parse_body();
    parse_inputs();
}

struct InstructionNode *parse_generate_intermediate_representation()
{
    parse_var_section();
    InstructionNode *programHead = parse_body();
    parse_inputs();
    return programHead;
}
